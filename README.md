

# **eBPF Research Daemon – Documentation**

This repository contains a minimal, research-focused eBPF daemon implemented in **C (for eBPF programs)** and **Go (for loading, controlling, and exposing APIs)**.
The objective is to create a testbed capable of:

* Dynamic port redirection
* DNS latency measurement
* Basic BPF map inspection
* Safe loading/unloading of BPF programs
* Serving a simple REST API for research use

This project is intended for learning, experimentation, and low-level networking research.

---

## **1. Repository Structure**

```
EBPF/
 ├── bpf/
 │    ├── redirect_kern.c
 │    ├── dns_latency.c
 │    ├── tcp_rtt.c                 
 │    ├── tcp_retransmit.c          
 │    ├── vmlinux.h
 │    ├── *.o (generated binaries)
 │
 └── daemon/
      ├── loader.go
      ├── server.go
      ├── controller.go
      ├── main.go
      ├── go.mod
      └── go.sum
```

### Explanation of Each File

#### **bpf/redirect_kern.c**

* Implements a `cgroup/connect4` eBPF program.
* Used to dynamically redirect outbound TCP connections.
* A map stores the redirect port so Go can update it.
* Attached to a cgroup created by the daemon.

#### **bpf/dns_latency.c**

* Uses **kprobes** to monitor DNS send/receive events.
* Records timestamp at request start (`dns_send`).
* Computes latency at response (`dns_recv`).
* Stores results in `dns_latency_ns` map.
* Requires `vmlinux.h` and architecture defines.

#### **bpf/tcp_rtt.c** 

* Measures TCP round-trip time via kprobes.
* Stores rtt values in a map.

#### **bpf/tcp_retransmit.c** 

* Hooks into kernel retransmit events.
* Allows counting TCP retransmissions.

#### **bpf/vmlinux.h**

* Auto-generated CO-RE header from your kernel's BTF.
* Describes kernel structs for safe offset access.
* Required for compiled eBPF programs.

---

## **2. Go Daemon Files**

#### **daemon/loader.go**

* Loads all BPF ELF files (redirect + dns).
* Pins maps to `/sys/fs/bpf`.
* Attaches cgroup program for redirect.
* Attaches kprobes for DNS latency.
* Provides functions to update maps (such as redirect port).
* Ensures maps/programs persist when daemon is running.

#### **daemon/controller.go**

* Simple helper file to expose internal state needed by the server.
* Provides access to redirect settings and DNS subsystem status.

#### **daemon/server.go**

* Implements HTTP REST API on port `8080`.
* Endpoints include:

  * `/state` – report active redirect port
  * `/set-redirect?port=X` – update redirect port
  * `/dns` – report DNS subsystem status
* Used to interact with the live eBPF environment.

#### **daemon/main.go**

* Entry point for the Go daemon.
* Calls the loader to initialize eBPF programs.
* Starts the HTTP API server.
* Runs as root.

---

## **3. Requirements**

Tested on:

* Ubuntu 22.04 / 24.04
* Kernel with BTF support
* libbpf 1.0+
* bpftool 7.0+
* Go 1.20+
* clang/llvm toolchain

Install dependencies:

```bash
sudo apt update
sudo apt install -y clang llvm libbpf-dev bpftool make git golang
```

---

## **4. Building BPF Programs**

Navigate to the bpf folder:

```bash
cd EBPF/bpf
```

Compile:

```bash
clang -O2 -g -target bpf -I$(pwd) -c redirect_kern.c -o redirect_kern.o
clang -O2 -g -target bpf -D__TARGET_ARCH_x86 -mcpu=v3 -I$(pwd) \
  -c dns_latency.c -o dns_latency.o
```

Check outputs:

```bash
ls -l *.o
```

---

## **5. Building and Running the Go Daemon**

Navigate to the daemon folder:

```bash
cd ../daemon
```

Build:

```bash
go build -o ebpf-daemon
```

Run:

```bash
sudo ./ebpf-daemon
```

Expected output:

```
Starting eBPF Daemon...
Loaded redirect_kern.o
Loaded dns_latency.o
API server running on :8080
```

---

## **6. Testing Guide**

A three-terminal setup is recommended.

---

### **Terminal 1 — Run the Daemon**

```
cd EBPF/daemon
sudo ./ebpf-daemon
```

---

### **Terminal 2 — Trigger Events**

#### Redirect Testing

Start a test server:

```
python3 -m http.server 6000
```

Set redirect port:

```
curl "http://localhost:8080/set-redirect?port=6000"
```

Test:

```
curl http://127.0.0.1:6001
```

If redirect is working, request reaches the 6000 server.

---

#### DNS Latency Testing

Generate DNS calls:

```
curl https://google.com
curl https://example.com
dig yahoo.com
```

---

### **Terminal 3 — Inspect BPF Maps**

List loaded programs:

```
sudo bpftool prog show | grep dns
```

Dump DNS latency results:

```
sudo bpftool map dump name dns_latency_ns
```

Dump redirect map:

```
sudo bpftool map dump name redirect_map
```

---

## **7. Known Issues and What We Encountered**

This section documents all problems discovered during development and their causes.

### **1. Missing BPF helpers**

Symptoms:

* `BPF_CORE_READ` undefined
* `__sk_common` undefined
* `bpf_htons` undefined

Cause:

* Kernel did not ship full BTF or CO-RE helpers.

Fix:

* Installed a newer kernel OR manually installed libbpf 1.x.

---

### **2. Missing `__TARGET_ARCH_x86`**

Symptoms:

* `Must specify a BPF target arch via __TARGET_ARCH_xxx`

Cause:

* clang needed architecture definition.

Fix:
Compile with:

```
-D__TARGET_ARCH_x86 -mcpu=v3
```

---

### **3. kprobe struct not found**

Symptoms:

* `struct trace_event_raw_sys_enter` incomplete

Cause:

* Kernel BTF missing sys_enter_getaddrinfo tracepoint.

Fix:

* Switched to kprobes on `udp_sendmsg` and `udp_recvmsg`.

---

### **4. redirect_kern not loading**

Symptoms:

* "unknown program redirect_kern"

Cause:

* Program name in Go did not match ELF symbol.

Fix:

* Check ELF using:

```
llvm-objdump -t redirect_kern.o
```

* Update Go struct to match program name.

---

### **5. Maps empty**

Symptoms:

* `dns_latency_ns` always empty.

Causes:

* Wrong hooks
* Wrong PID handling
* DNS resolved by systemd-resolved (127.0.0.53)
* Wrong kprobe signature

Fix:

* Hook directly on kernel socket send/receive functions.

---

