# PriV2I 

V2I evaluation on Veins: vehicles and RSUs exchange fixed-size messages to measure end-to-end (round-trip) latency and packet delivery ratio (PDR).

## Overview
- **Platform:** Veins 5.2 with OMNeT++ 5.6.2 and SUMO 1.8.0
- **Application:** `PriV2IApp` attached to vehicles and RSUs
- **Physical layer:** 802.11p at 12 Mb/s
- **Traffic pattern (one round per vehicle):**
  - **RSU → Vehicle:** 296 bytes, **unicast once per vehicle** when the vehicle enters the RSU’s radius.
  - **Vehicle → RSU:** 696 bytes, **single unicast reply** immediately after receiving its first RSU downlink.
- **Simulation time:** 3600 seconds
- **Outputs:** round-trip latency vectors; per-direction TX/RX counters; round-trip PDR/loss (scalars).
  - (Optional) Per-direction latency vectors can be recorded if enabled in the NED statistics.

## Prepare the road network and traffic
1. Obtain a road map (e.g., from OSM) and convert it to a SUMO network.
2. Generate vehicle routes using a random seed so trips are produced automatically over the one-hour horizon.
3. Reference the network and routes in the SUMO configuration and start SUMO via a TraCI launcher; ensure the port matches the OMNeT++ configuration.

## Compile `PriV2IApp`
Build with your usual OMNeT++/Veins workflow. Ensure `PriV2IApp` is included in the target and linked against your local Veins installation.

## Run the simulation
Use your own `omnetpp.ini`. At minimum, ensure:
- The network is set and the simulation limit is 3600 s.
- TraCI settings point to your SUMO files and chosen port.
- 802.11p parameters use 12 Mb/s with suitable TX power; propagation/decider models reference your config.
- `PriV2IApp` is bound to both RSUs and vehicles.
- **Key app params:** `payloadDownlink=296B` (RSU→vehicle), `payloadUplink=696B` (vehicle→RSU).
- RSU positions in the scenario match your INI coordinates.
- Scalar and vector recording are enabled.

## Metrics and interpretation
- **Round-trip latency:** measured at the RSU (time from RSU unicast to vehicle reply arrival).
- **Counts:** per-direction TX/RX scalars for RSU→vehicle and vehicle→RSU.
- **PDR:** `roundtrip.pdr = (# vehicle→RSU replies received) / (# RSU→vehicle unicasts sent)`.

## Notes
- Results depend on the road network, traffic density, RSU radius, and propagation settings; such variation is expected.
- Parameters (intervals, payload sizes, radius) can be set as NED defaults or overridden in `omnetpp.ini` for different scenarios.

