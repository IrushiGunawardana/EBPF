// dns_latency.c - classic kprobe DNS latency measurement
#include <vmlinux.h>
#include <bpf/bpf_helpers.h>
#include <bpf/bpf_tracing.h>

char LICENSE[] SEC("license") = "GPL";

struct {
    __uint(type, BPF_MAP_TYPE_HASH);
    __uint(max_entries, 1024);
    __type(key, u32);
    __type(value, u64);
} dns_start SEC(".maps");

struct {
    __uint(type, BPF_MAP_TYPE_HASH);
    __uint(max_entries, 1024);
    __type(key, u32);
    __type(value, u64);
} dns_latency_ns SEC(".maps");

// ENTRY
SEC("kprobe/tcp_v4_connect")
int dns_send(struct pt_regs *ctx)
{
    u32 pid = bpf_get_current_pid_tgid() >> 32;
    u64 ts = bpf_ktime_get_ns();
    bpf_map_update_elem(&dns_start, &pid, &ts, BPF_ANY);
    return 0;
}

// EXIT
SEC("kprobe/tcp_rcv_state_process")
int dns_recv(struct pt_regs *ctx)
{
    u32 pid = bpf_get_current_pid_tgid() >> 32;

    u64 *start = bpf_map_lookup_elem(&dns_start, &pid);
    if (!start)
        return 0;

    u64 delta = bpf_ktime_get_ns() - *start;
    bpf_map_update_elem(&dns_latency_ns, &pid, &delta, BPF_ANY);

    bpf_map_delete_elem(&dns_start, &pid);
    return 0;
}

