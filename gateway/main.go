package main

import (
	"bufio"
	"bytes"
	"encoding/json"
	"fmt"
	"log"
	"net/http"

	"github.com/tarm/serial"
)

type Telemetry struct {
	Node  string  `json:"node"`
	Temp  float64 `json:"temp"`
	Light int     `json:"light"`
}

func main() {
	config := &serial.Config{Name: "/dev/cu.usbmodem103", Baud: 115200}
	stream, err := serial.OpenPort(config)
	if err != nil {
		log.Fatal(err)
	}

	scanner := bufio.NewScanner(stream)
	targetURL := "http://gappi.local:8086/write"

	fmt.Println("Gateway transmitting to: ", targetURL)

	for scanner.Scan() {
		var data Telemetry
		if err = json.Unmarshal(scanner.Bytes(), &data); err != nil {
			continue
		}

		payload, _ := json.Marshal(data)
		var resp *http.Response
		resp, err = http.Post(targetURL, "application/json", bytes.NewBuffer(payload))
		if err != nil {
			log.Printf("Failed to ship data: %v", err)
			continue
		}
		resp.Body.Close()
		fmt.Printf("Shipped: %.2fC\n", data.Temp)
	}
}
