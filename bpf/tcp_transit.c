#include <vmlinux.h>
#include <bpf/bpf_tracing.h>
#include <bpf/bpf_helpers.h>

char LICENSE[] SEC("license") = "GPL";

struct {
    __uint(type, BPF_MAP_TYPE_ARRAY);
    __uint(max_entries, 1);
    __type(key, u32);
    __type(value, u64);
} retransmits SEC(".maps");

SEC("kprobe/tcp_retransmit_skb")
int tp_retransmit(struct pt_regs *ctx)
{
    u32 key = 0;
    u64 *val = bpf_map_lookup_elem(&retransmits, &key);
    if (!val) return 0;

    __sync_fetch_and_add(val, 1);
    return 0;
}
