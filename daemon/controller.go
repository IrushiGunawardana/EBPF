package main

import (
	"net/http"
	"strconv"

	"github.com/gin-gonic/gin"
)

// Global runtime state
type RuntimeState struct {
	RedirectPort uint16 `json:"redirect_port"`
	DNSActive    bool   `json:"dns_active"`
}

// Shared state
var state = RuntimeState{
	RedirectPort: 0,
	DNSActive:    true,
}



// GET /state
func GetState(c *gin.Context) {
	c.JSON(http.StatusOK, state)
}

// GET /dns
func GetDNS(c *gin.Context) {
	c.String(http.StatusOK, "DNS latency measurement active")
}

// GET /set-redirect?port=6000
func SetRedirectPort(c *gin.Context) {
	portStr := c.Query("port")
	if portStr == "" {
		c.JSON(http.StatusBadRequest, gin.H{"error": "missing port parameter"})
		return
	}

	p64, err := strconv.ParseUint(portStr, 10, 16)
	if err != nil {
		c.JSON(http.StatusBadRequest, gin.H{"error": "invalid port"})
		return
	}

	port := uint16(p64)

	// Update map in kernel
	if err := UpdateRedirectPort(port); err != nil {
		c.JSON(http.StatusInternalServerError, gin.H{
			"error": "failed to update BPF redirect port",
		})
		return
	}

	state.RedirectPort = port

	c.JSON(http.StatusOK, state)
}

// GET /metrics
func GetMetrics(c *gin.Context) {
	metrics, err := ReadDNSLatency()
	if err != nil {
		c.JSON(http.StatusInternalServerError, gin.H{"error": "failed to read DNS metrics"})
		return
	}
	c.JSON(http.StatusOK, metrics)
}
