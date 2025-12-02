package main

import (
    "fmt"
    "log"
    "net/http"
)

func stateHandler(w http.ResponseWriter, r *http.Request) {
    fmt.Fprintf(w, "DNS + TCP monitoring active")
}

func dnsHandler(w http.ResponseWriter, r *http.Request) {
    fmt.Fprintf(w, "DNS latency active")
}

func StartServer() {
    http.HandleFunc("/state", stateHandler)
    http.HandleFunc("/dns", dnsHandler)

    log.Fatal(http.ListenAndServe(":8080", nil))
}
