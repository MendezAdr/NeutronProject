# System Architecture

## Overview
[High-level description of the system architecture]

## Component Diagram

```mermaid
graph TB
    subgraph "Client Layer"
        Web[Web App]
        Mobile[Mobile App]
        Desktop[Desktop App]
    end
    
    subgraph "API Gateway"
        Gateway[API Gateway / Load Balancer]
    end
    
    subgraph "Services"
        Auth[Auth Service]
        Core[Core Service]
        Sync[Sync Service]
        Storage[Storage Service]
    end
    
    subgraph "Data Layer"
        DB[(Primary DB)]
        Cache[(Cache)]
        Blob[Blob Storage]
    end
    
    Web --> Gateway
    Mobile --> Gateway
    Desktop --> Gateway
    Gateway --> Auth
    Gateway --> Core
    Gateway --> Sync
    Core --> DB
    Core --> Cache
    Sync --> Blob
    Storage --> Blob
```

## Component Specifications

### Component: [Name]
- **Responsibility**: [Single responsibility]
- **Interfaces**: [APIs, events, contracts]
- **Dependencies**: [Other components it calls]
- **Technology**: [Language, framework, runtime]
- **Deployment**: [Container, serverless, binary]
- **Scaling**: [Stateless, stateful, sharding strategy]

### Component: [Name]
- **Responsibility**: 
- **Interfaces**: 
- **Dependencies**: 
- **Technology**: 
- **Deployment**: 
- **Scaling**: 

## Data Flow

### Flow: [Name]
1. [Step 1: Component A does X]
2. [Step 2: Component B receives Y]
3. [Step 3: Component C processes Z]
4. [Step 4: Response returns]

### Flow: [Name]

## Interface Definitions

### API: [Name]
- **Protocol**: [REST/GraphQL/gRPC/WebSocket]
- **Authentication**: [JWT/OAuth2/mTLS]
- **Rate Limits**: [Requests/sec]
- **Endpoints**:
  - `METHOD /path` - [Description]
    - Request: [Schema reference]
    - Response: [Schema reference]
    - Errors: [Error codes]

### Event: [Name]
- **Transport**: [Kafka/RabbitMQ/NATS/HTTP]
- **Schema**: [Avro/Protobuf/JSON Schema reference]
- **Producers**: [Components]
- **Consumers**: [Components]

## Technology Stack

| Layer | Technology | Version | Justification (Context7) |
|-------|------------|---------|-------------------------|
| Language | [Rust/Go/TypeScript] | [x.y.z] | [Context7 citation] |
| Framework | [Actix/Axum/Next.js] | [x.y.z] | [Context7 citation] |
| Database | [PostgreSQL/SQLite] | [x.y.z] | [Context7 citation] |
| Cache | [Redis/Valkey] | [x.y.z] | [Context7 citation] |
| Messaging | [Kafka/NATS] | [x.y.z] | [Context7 citation] |
| Auth | [Ory/Kratos/Clerk] | [x.y.z] | [Context7 citation] |
| Observability | [OpenTelemetry/Grafana] | [x.y.z] | [Context7 citation] |
| Build | [xmake/CMake/Bazel] | [x.y.z] | [Context7 citation] |
| CI/CD | [GitHub Actions/GitLab] | - | [Context7 citation] |

## Cross-Cutting Concerns

### Logging
- **Format**: [JSON structured]
- **Levels**: [trace/debug/info/warn/error]
- **Correlation**: [Trace IDs, span IDs]
- **Output**: [stdout, file, syslog, OTLP]

### Configuration
- **Source**: [Environment variables, config files, Consul, etcd]
- **Schema**: [Validation library]
- **Secrets**: [Vault, AWS Secrets Manager, SOPS]

### Error Handling
- **Strategy**: [Result types, exceptions, error codes]
- **Retry**: [Exponential backoff, circuit breaker]
- **Dead Letter**: [Queue for failed messages]

### Security
- **Transport**: [TLS 1.3, mTLS]
- **Auth**: [OIDC, JWT, API keys]
- **Authorization**: [RBAC, ABAC, policies]
- **Audit**: [Structured audit logs]

## Platform-Specific Architecture

### Windows
- **UI Framework**: [WinUI 3 / WPF / WinForms]
- **Packaging**: [MSIX / ClickOnce / EXE]
- **System Integration**: [WinRT, COM, Win32]
- **Store**: [Microsoft Store / Winget / Chocolatey]

### Linux
- **UI Framework**: [GTK4 / Qt6 / Tauri / Electron]
- **Packaging**: [Flatpak / AppImage / DEB/RPM / Snap]
- **System Integration**: [systemd, D-Bus, Wayland/X11]
- **Distribution**: [Flathub / Snapcraft / Distro repos]

### Android
- **UI Framework**: [Jetpack Compose / XML Views / Flutter]
- **Packaging**: [AAB / APK]
- **System Integration**: [JNI, NDK, Android SDK]
- **Store**: [Google Play / F-Droid / Direct]

### iOS/macOS
- **UI Framework**: [SwiftUI / UIKit / AppKit]
- **Packaging**: [IPA / DMG / PKG]
- **System Integration**: [Swift/ObjC, Foundation, Cocoa]
- **Store**: [App Store / TestFlight / Direct]

## Deployment Architecture

```mermaid
graph TB
    subgraph "Development"
        Dev[Local Dev]
    end
    
    subgraph "CI/CD"
        Build[Build]
        Test[Test]
        Security[Security Scan]
        Package[Package]
    end
    
    subgraph "Environments"
        Staging[Staging]
        Prod[Production]
    end
    
    Dev --> Build
    Build --> Test
    Test --> Security
    Security --> Package
    Package --> Staging
    Staging --> Prod
```

## Data Model

### Entity: [Name]
- **Fields**: [Field: Type, Constraints]
- **Indexes**: [Index definitions]
- **Relationships**: [Foreign keys, references]

## Security Architecture

### Threat Model (STRIDE)
| Threat | Mitigation |
|--------|------------|
| Spoofing | [Mitigation] |
| Tampering | [Mitigation] |
| Repudiation | [Mitigation] |
| Information Disclosure | [Mitigation] |
| Denial of Service | [Mitigation] |
| Elevation of Privilege | [Mitigation] |

### Trust Boundaries
- [Boundary 1]: [Description, controls]
- [Boundary 2]: [Description, controls]

## Observability Architecture

### Metrics
- **Infrastructure**: [CPU, memory, disk, network]
- **Application**: [Request rate, latency, errors, business metrics]
- **Collection**: [Prometheus, OTLP]
- **Visualization**: [Grafana dashboards]

### Tracing
- **Instrumentation**: [OpenTelemetry auto/manual]
- **Sampling**: [Rate, tail-based]
- **Backend**: [Jaeger, Tempo, Zipkin]

### Logging
- **Structured**: [JSON with trace correlation]
- **Aggregation**: [Loki, Elasticsearch, CloudWatch]
- **Alerting**: [Prometheus Alertmanager, PagerDuty]

## Disaster Recovery

### Backup Strategy
- **Frequency**: [Continuous, hourly, daily]
- **Retention**: [7 days, 30 days, 1 year]
- **Testing**: [Monthly restore tests]

### Failover
- **RTO**: [Recovery Time Objective]
- **RPO**: [Recovery Point Objective]
- **Strategy**: [Active-passive, active-active, pilot light]

## Graphify Analysis Results

### Key Communities Identified
- [Community 1]: [Description, nodes]
- [Community 2]: [Description, nodes]

### God Nodes (High Centrality)
- [Node 1]: [Why it's critical]
- [Node 2]: [Why it's critical]

### Integration Points
- [Existing component] → [New component]: [Path, coupling]

## Context7 Validation

### Technology Decisions Validated
| Decision | Library | Version | Key Finding |
|----------|---------|---------|-------------|
| [Decision] | [Library] | [Version] | [Finding with citation] |

## Open Questions
- [Question 1]
- [Question 2]