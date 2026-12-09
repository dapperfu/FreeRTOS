# **Cursor Development Plan: FreeRTOS e200 Architecture Port**

## **1. Objective**

Develop a native, maintainable FreeRTOS port for the Power Architecture e200 family of processor cores.

The implementation SHALL follow existing FreeRTOS porting conventions and be structured as though it were intended for submission to the upstream FreeRTOS project.

The objective is to provide developers and engineers with a reusable FreeRTOS port, rather than requiring each application to maintain its own modified FreeRTOS implementation.

The scope is strictly limited to:

- FreeRTOS architecture-specific porting.
- Processor core-specific implementations where necessary.
- Microcontroller-specific implementations where necessary.
- Periodic tick and tickless idle operation.
- Static and dynamic memory allocation.
- Minimal working examples.
- Documentation and verification of the port.

Do not introduce unrelated functionality, dependencies, frameworks or tooling.

## **2. Mandatory development rules**

Before modifying any code, SHALL read and follow:

```
.cursor/rules/
.cursor/rules/git/
```

Read any additional applicable repository instructions.

All implementation decisions SHALL prioritize:

1. Existing FreeRTOS conventions.
2. Minimal changes to the FreeRTOS kernel.
3. Code reuse.
4. Maintainability.
5. Correctness against authoritative reference material.
6. Simplicity.

All commits SHALL be atomic and follow the existing Git commit message template exactly.

Do not invent a new commit message format or modify existing project rules.

## **3. Review existing FreeRTOS implementations**

### **3.1 Existing AI-generated ports**

Inspect and compare all eight existing implementations:

```
./examples/basics/Blink5/FreeRTOS
./examples/basics/HeartBeatCAN/FreeRTOS
./examples/basics/Hello_World_FreeRTOS/FreeRTOS
./examples/basics/Heartbeats-cursor/FreeRTOS
./examples/applications/Turn_Signal_MPC5744P/FreeRTOS
./examples/applications/FreeRTOS_XCP_MPC5744P/FreeRTOS
./examples/applications/LED_Blink_XCP_MPC5744P/FreeRTOS
./examples/applications/Fault_Manager_MPC5744P/FreeRTOS
```

Review each implementation for the following:

| Component               | Purpose                                        |
| ----------------------- | ---------------------------------------------- |
| `port.c`                | Architecture-specific scheduler implementation |
| `portmacro.h`           | Architecture-specific types and macros         |
| Assembly files          | Context saving and restoration                 |
| Interrupt handlers      | Interrupt handling and scheduling              |
| Exception handlers      | Processor exception integration                |
| Timer configuration     | Scheduler time base                            |
| Tickless implementation | Tick suppression and compensation              |
| `FreeRTOSConfig.h`      | Configuration requirements                     |
| Heap implementation     | Memory allocation                              |
| Startup code            | Architecture initialization dependencies       |
| Kernel changes          | Potentially unnecessary modifications          |

Identify common code, implementation differences, duplicated functionality and potential defects.

These existing implementations SHALL be treated as reference material, not authoritative sources of correctness.

### **3.2 Existing FreeRTOS ports**

Inspect the existing ports within the FreeRTOS `portable/` directory.

Pay particular attention to existing PowerPC ports and ports that demonstrate clean separation between architecture-specific and device-specific functionality.

Use existing implementations to establish conventions for:

- Directory organization.
- File naming.
- Function naming.
- Variable naming.
- Assembly implementation.
- Interrupt handling.
- Scheduler integration.
- Tickless idle implementation.
- Code and comment formatting.

Where an established FreeRTOS mechanism exists, use it rather than creating a new mechanism.

## **4. Architectural organization**

Determine the most logical division between compiler-specific, architecture-specific, core-specific and chip-specific functionality.

Do not assume that each core or chip requires a completely independent port.

### **FreeRTOS Kernel**

Preferably unmodified

### **Common e200 Port**

Shared architecture and compiler functionality

**Core-specific code**

Only where required

**Chip-specific code**

Only where required

Static / Tick

Static / Tickless

Dynamic / Tick

Dynamic / Tickless

### **FreeRTOS Example**

Minimal working application

### **4.1 Proposed directory structure**

The following is illustrative. Establish the actual structure after reviewing existing FreeRTOS conventions.

```
portable/
├── LLVM/
│   └── PowerPC_e200/
│       ├── port.c
│       ├── portmacro.h
│       └── portasm.S
│
├── core/
│   ├── e200z0/
│   ├── e200z1/
│   ├── e200z2/
│   ├── e200z3/
│   ├── e200z4/
│   ├── e200z6/
│   └── e200z7/
│
├── chips/
│   └── MPC5744P/
│       ├── portchip.c
│       ├── portchip.h
│       ├── static-tick/
│       │   └── FreeRTOSConfig.h
│       ├── static-tickless/
│       │   └── FreeRTOSConfig.h
│       ├── dynamic-tick/
│       │   └── FreeRTOSConfig.h
│       └── dynamic-tickless/
│           └── FreeRTOSConfig.h
│
├── example/
│   ├── main.c
│   ├── Makefile
│   └── README.md
│
└── MemMang/
    └── ...
```

Do not create empty directories or placeholder implementations for unsupported cores or chips.

If core-specific and chip-specific directories are more appropriately located beneath the compiler-specific e200 port directory, organize them accordingly.

The simplest idiomatic FreeRTOS implementation SHALL take precedence over this illustrative directory structure.

### **4.2 Separation of responsibilities**

| Functionality             | Implementation location |
| ------------------------- | ----------------------- |
| Common e200 functionality | Common port             |
| Compiler ABI dependencies |                         |
