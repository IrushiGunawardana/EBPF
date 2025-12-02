#include <vmlinux.h>
#include <bpf/bpf_helpers.h>

char LICENSE[] SEC("license") = "GPL";

// map holds desired port
struct {
    __uint(type, BPF_MAP_TYPE_ARRAY);
    __uint(max_entries, 1);
    __type(key, u32);
    __type(value, u16);
} redirect_port SEC(".maps");

SEC("cgroup/connect4")
int redirect_port_fn(struct bpf_sock_addr *ctx)
{
    u32 key = 0;
    u16 *target = bpf_map_lookup_elem(&redirect_port, &key);
    if (!target) return 1;

    ctx->user_port = bpf_htons(*target);
    return 1;
}
