package main

import (
    "log"
    "os"

    "github.com/cilium/ebpf"
    "github.com/cilium/ebpf/link"
)

type BPFObjects struct {
    RedirectPort     *ebpf.Program `ebpf:"redirect_port_fn"`
    DnsSend          *ebpf.Program `ebpf:"dns_send"`
    DnsRecv          *ebpf.Program `ebpf:"dns_recv"`
    RttSend          *ebpf.Program `ebpf:"rtt_send"`
    RttRecv          *ebpf.Program `ebpf:"rtt_recv"`
    TpRetransmit     *ebpf.Program `ebpf:"tp_retransmit"`
}

func LoadAllBPF() *BPFObjects {
    objs := BPFObjects{}

    files := []string{
        "redirect_kern.o",
        "dns_latency.o",
        "tcp_rtt.o",
        "tcp_retransmit.o",
    }

    for _, f := range files {
        spec, err := ebpf.LoadCollectionSpec("/home/irushig/ebpf-daemon/bpf/" + f)
        if err != nil { log.Fatal(err) }
        spec.LoadAndAssign(&objs, nil)
        log.Println("Loaded", f)
    }

    // attach redirect
    cgroup := "/sys/fs/cgroup"
    link.AttachCgroupInet4Connect(cgroup, objs.RedirectPort)

    // attach kprobes
    link.Kprobe("tcp_v4_connect", objs.DnsSend, nil)
    link.Kprobe("tcp_rcv_state_process", objs.DnsRecv, nil)
    link.Kprobe("tcp_sendmsg", objs.RttSend, nil)
    link.Kprobe("tcp_cleanup_rbuf", objs.RttRecv, nil)
    link.Kprobe("tcp_retransmit_skb", objs.TpRetransmit, nil)

    return &objs
}
