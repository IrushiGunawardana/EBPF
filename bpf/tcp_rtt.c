#include <vmlinux.h>
#include <bpf/bpf_tracing.h>
#include <bpf/bpf_helpers.h>

char LICENSE[] SEC("license") = "GPL";

struct {
    __uint(type, BPF_MAP_TYPE_HASH);
    __uint(max_entries, 4096);
    __type(key, u32);
    __type(value, u64);
} rtt_start SEC(".maps");

struct {
    __uint(type, BPF_MAP_TYPE_HASH);
    __uint(max_entries, 4096);
    __type(key, u32);
    __type(value, u64);
} tcp_rtt_ns SEC(".maps");

SEC("kprobe/tcp_sendmsg")
int rtt_send(struct pt_regs *ctx)
{
    u32 pid = bpf_get_current_pid_tgid() >> 32;
    u64 ts = bpf_ktime_get_ns();
    bpf_map_update_elem(&rtt_start, &pid, &ts, BPF_ANY);
    return 0;
}

SEC("kprobe/tcp_cleanup_rbuf")
int rtt_recv(struct pt_regs *ctx)
{
    u32 pid = bpf_get_current_pid_tgid() >> 32;

    u64 *start = bpf_map_lookup_elem(&rtt_start, &pid);
    if (!start)
        return 0;

    u64 delta = bpf_ktime_get_ns() - *start;
    bpf_map_update_elem(&tcp_rtt_ns, &pid, &delta, BPF_ANY);

    bpf_map_delete_elem(&rtt_start, &pid);
    return 0;
}

