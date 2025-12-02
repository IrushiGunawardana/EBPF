package main

import "log"

func main() {
    log.Println("Starting eBPF Daemon...")
    LoadAllBPF()
    StartServer()
}
