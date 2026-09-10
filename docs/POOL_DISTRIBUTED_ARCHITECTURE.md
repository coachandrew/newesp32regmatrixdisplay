# Distributed Pool and Multi-Piste Architecture

## Status

Design direction agreed on 2026-09-10. This document records the planned architecture before implementation. It is not yet a firmware or protocol implementation.

## Goal

Support both the existing single-pool/single-piste workflow and larger club pools where all fencers fence each other across multiple pistes.

The existing single-piste behavior remains available as the default. Multi-piste operation is an optional distributed mode.

## Device Roles

The same ESP32-S3 firmware supports three configured roles:

```text
STANDALONE
MASTER
SLAVE
```

The default role is `STANDALONE`.

### STANDALONE

- One ESP32-S3 operates one pool and one piste.
- The existing web page, pool matrix, bout flow, and DE workflow remain available.
- No master/slave network is required.
- This mode must remain usable without MQTT or another coordinator.

### MASTER

The master owns the pool-level event state:

- Fencer roster
- Pool configuration
- Complete round-robin schedule
- Flight grouping
- Selected piste IDs
- Accepted results
- Pool matrix and standings
- Event persistence and recovery

The master may also operate its own local physical piste. In that configuration it is both the pool coordinator and Piste 1.

### SLAVE

A slave operates one physical piste and receives assignments from the master:

- Local score reading
- Local bout state machine
- Timer, lights, cards, and priority
- Local display
- Assignment acknowledgement
- Bout result reporting

A slave does not own the pool schedule or standings.

## Master Module Boundaries

```text
Master ESP32
├── Scheduler
├── Pool Manager
├── Result Engine
└── Network Manager
```

### Scheduler

Responsible only for scheduling:

- Generate every round-robin pairing once
- Group compatible pairings into flights
- Ensure a fencer appears at most once in a flight
- Prefer fair rest between bouts
- Assign bouts to the selected piste IDs
- Preserve the generated order

The Scheduler receives the administrator's selected piste list. It should not silently choose a different number of pistes.

### Pool Manager

The Pool Manager is the master-side owner of the event lifecycle:

- Event and pool identity
- Roster
- Pool status
- Current flight
- Bout records and history
- Piste registration state
- Configuration locking
- Recovery after reboot

The Pool Manager coordinates the Scheduler, Result Engine, and Network Manager.

### Result Engine

Responsible for validating and applying results:

- Validate event, pool, flight, bout, and piste identity
- Validate fencer identities against the assignment
- Validate score limits
- Reject duplicate results safely
- Calculate winner and standings
- Update the pool matrix
- Detect completed flights and completed pools

The Result Engine does not assign the next flight.

### Network Manager

Responsible only for transport:

- MQTT connection and subscriptions
- JSON encoding and decoding
- Registration and acknowledgements
- Retries and reconnects
- Duplicate delivery handling
- Publishing master state

It must pass decoded messages to the Pool Manager rather than modifying pool state directly.

## Piste Module Boundaries

```text
Piste ESP32
├── Score Reader
├── State Machine
├── Display
└── Network Client
```

The local `State Machine` is the only owner of the active bout state on a piste. The Display renders snapshots from it, and the Network Client sends its state and results.

The current local `PisteState` remains appropriate for this role.

## Administrator Piste Selection

The administrator selects which registered pistes participate in a pool. The system may provide a recommended number, but the administrator's selection is authoritative.

Example configuration:

```json
{
  "eventId": 42,
  "poolId": "P1",
  "fencerCount": 12,
  "pisteCount": 3,
  "pisteIds": [1, 2, 4]
}
```

Registered pistes and selected pistes are separate concepts. A pool may use non-consecutive IDs such as `[1, 3, 5]`.

The selected pistes must be:

- Registered with the master
- Online and available
- Unique
- No more than `floor(fencerCount / 2)`

The selected piste count is locked when the schedule starts. Changing it requires stopping or resetting the pool and explicitly rebuilding the remaining schedule.

Suggested recommendations are only starting values:

| Fencers | Suggested pistes |
|---:|---:|
| 4-6 | 1-2 |
| 7-10 | 2 |
| 11-16 | 2-3 |
| 17-24 | 4-5 |
| 25+ | Based on available hardware |

The administrator may deliberately select fewer pistes.

## Flight Scheduling

The first distributed implementation uses fixed flights:

1. Assign the current flight to all selected pistes.
2. Wait until every bout in the flight is complete.
3. Apply all results and update standings.
4. Assign the next flight.

Rolling assignment is deferred because it makes rest fairness, supervision, and recovery more complicated.

For `N` fencers, the total number of pool bouts is:

$$
B = \frac{N(N-1)}{2}
$$

A flight must never contain two bouts involving the same fencer. Odd-sized pools naturally leave one fencer resting in a complete round, although the scheduler may produce a more efficient fair ordering.

## State and Message Model

The active flight is a master state snapshot. It is not the only communication mechanism.

```json
{
  "protocol": "POOL_CONTROL",
  "version": "1.0",
  "eventId": 42,
  "poolId": "P1",
  "flight": 1,
  "status": "ACTIVE",
  "seq": 18,
  "ts": 1757453210,
  "bouts": [
    {
      "boutId": 1,
      "pisteId": 1,
      "leftFencerId": 1,
      "rightFencerId": 11,
      "status": "ACTIVE",
      "scoreLeft": 0,
      "scoreRight": 0,
      "cardLeft": 0,
      "cardRight": 0,
      "priority": "NONE",
      "timerSeconds": 180,
      "timerRunning": false
    }
  ]
}
```

Required identity fields:

- `eventId`
- `poolId`
- `flight`
- `boutId`
- `pisteId`
- `leftFencerId`
- `rightFencerId`

`boutId` is unique across the complete event, not merely within a flight.

Fencer names should normally be held in a separate roster document and referenced by ID. Names may be included in assignment messages for local display convenience.

## Message Flow

```text
Master -> Piste: ASSIGN_BOUT
Piste -> Master: BOUT_ASSIGNED / ACK
Master -> Piste: START_BOUT (when applicable)
Piste -> Master: BOUT_STATE or SCORE_UPDATE
Piste -> Master: BOUT_COMPLETE
Master -> Piste: RESULT_ACCEPTED
Master -> All: updated active-flight and pool state
```

A result must identify the event, pool, flight, bout, and piste. The master validates that the result matches the assignment before accepting it.

Result delivery is acknowledged and idempotent. A repeated result with the same event and bout identity is treated as a duplicate, not a new bout.

The piste owns the physical real-time timer. The master receives timer snapshots but does not control the timer through network latency.

## MQTT Topic Direction

MQTT is the planned transport over a local Wi-Fi network. Internet access is not required.

The broker may run on a local router, Raspberry Pi, or other local host. The master and pistes are MQTT clients.

Proposed topics:

```text
openpiste/event/{eventId}/pool/{poolId}/state
openpiste/event/{eventId}/pool/{poolId}/roster
openpiste/event/{eventId}/pool/{poolId}/active-flight
openpiste/event/{eventId}/pool/{poolId}/piste/{pisteId}/assignment
openpiste/event/{eventId}/pool/{poolId}/piste/{pisteId}/ack
openpiste/event/{eventId}/pool/{poolId}/piste/{pisteId}/result
```

Current master state and assignments may be retained for reconnecting nodes. Completion events and acknowledgements should not normally be retained.

## Persistence and Recovery

The master must persist enough information to recover after power loss:

- Event and pool identity
- Roster
- Generated schedule
- Bout results
- Current flight
- Piste assignments
- Sequence numbers

A slave persists its current assignment and an unacknowledged result. On reconnect, the master may resend an assignment; the slave must treat an identical assignment as a repeat and acknowledge it again without resetting a completed result incorrectly.

## Event States

Pool states:

```text
CONFIGURING
READY
ACTIVE
PAUSED
COMPLETE
```

Bout states:

```text
UNSCHEDULED
ASSIGNED
ACKNOWLEDGED
READY
ACTIVE
COMPLETE
CANCELLED
```

Piste states:

```text
OFFLINE
CONNECTED
READY
FENCING
WAITING_RESULT
```

Role changes and piste-count changes require the event to be stopped or reset. They must not alter a live event silently.

## Compatibility Rules

- `STANDALONE` remains the default role.
- The current single-piste pool flow remains available.
- The current local scoring and display state remains shared by all roles.
- A slave cannot edit the roster, schedule, or standings.
- A pool is either standalone or distributed; both control paths cannot modify the same active pool.
- The master is authoritative for pool scheduling and accepted results.
- A piste is authoritative for its own physical live scoring state.

## First Implementation Scope

The implementation should proceed in this order:

1. Preserve and test the existing standalone mode.
2. Add stored role and piste configuration.
3. Add master/slave registration.
4. Add shared protocol models.
5. Add a fixed-flight scheduler.
6. Support two pistes first.
7. Send assignments to slave pistes.
8. Receive acknowledged, idempotent results.
9. Update the master pool matrix and standings.
10. Add persistence and recovery testing.
11. Expand to three, four, and five pistes.
12. Integrate distributed Direct Elimination only after pool operation is stable.

Automatic discovery, rolling scheduling, and advanced security are deferred until the two-piste workflow is reliable.
