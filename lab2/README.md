# Lab 2: Airline Management System (C# / .NET 8)

Airline-domain variant of the transport-company lab. The transport model (clients, cargo,
vehicles, drivers, warehouses, orders) is mapped onto passengers, baggage, aircraft,
pilots, hangars and bookings.

## Build, test, run (console only, no IDE needed)

Requires the .NET 8 SDK.

```bat
cd lab2
dotnet build Airline.sln
dotnet test Airline.Tests --collect:"XPlat Code Coverage"
dotnet run --project Airline
```

`dotnet run --project Airline` starts the interactive CLI menu (register passengers,
add aircraft and routes, create/confirm/cancel bookings, payments, baggage check-in,
parking, maintenance, feedback, metrics, finance report).

## Class model

Row format: `Class | fields | methods | related classes`.

| Class | Fields | Methods | Associations (related classes) |
|---|---|---|---|
| Address | 5 | 3 | - |
| AirTrafficInfo | 3 | 3 | - |
| Aircraft | 9 | 6 | Pilot, GPSPosition |
| Airline | 6 | 7 | Passenger, Aircraft, Employee, Booking |
| Airliner | 3 | 4 | Aircraft |
| Baggage | 8 | 5 | - |
| Booking | 11 | 7 | Passenger, FlightRoute, Aircraft |
| CargoPlane | 9 | 6 | Aircraft |
| CustomerFeedback | 2 | 5 | - |
| Dispatcher | 5 | 6 | FlightRoute, Pilot, Aircraft, Booking |
| Employee | 8 | 6 | - |
| ExpenseTracker | 2 | 4 | - |
| FlightRoute | 7 | 5 | GPSPosition, Aircraft |
| FlightTrackingSystem | 2 | 5 | Aircraft, FlightRoute, GPSPosition |
| FuelConsumption | 4 | 3 | Aircraft |
| GPSPosition | 3 | 2 | - |
| GroundSupportEquipment | 5 | 5 | GPSPosition |
| Hangar | 6 | 5 | Address, Aircraft, Baggage |
| HangarManager | 4 | 6 | StorageUnit, StorageZone, Baggage |
| Invoice | 7 | 4 | Booking, Passenger |
| LoyaltyProgram | 2 | 2 | - |
| MaintenanceRecord | 7 | 3 | Aircraft, Technician |
| Metrics | 10 | 9 | PerformanceMetric, FuelConsumption, AirTrafficInfo |
| OperationsManager | 3 | 6 | FlightRoute, Hangar, Aircraft, Airline, FlightTrackingSystem |
| Passenger | 7 | 6 | Booking, FlightRoute, Aircraft, LoyaltyProgram, CustomerFeedback |
| Payment | 7 | 4 | Invoice, Passenger |
| PerformanceMetric | 4 | 3 | - |
| Pilot | 5 | 6 | Aircraft |
| ProfitAnalyzer | 4 | 7 | - |
| Rack | 4 | 1 | StorageZone |
| RegionalJet | 4 | 4 | Aircraft, FlightRoute |
| Salary | 8 | 4 | Employee |
| ServiceManagement | 7 | 10 | CustomerFeedback, ServiceQualityMonitor, LoyaltyProgram |
| ServiceQualityMonitor | 3 | 4 | CustomerFeedback |
| SpecialBaggage | 8 | 8 | Baggage |
| StorageUnit | 8 | 7 | StorageZone, Baggage |
| StorageZone | 5 | 2 | StorageUnit |
| TaxCalculator | 2 | 4 | - |
| Technician | 2 | 4 | Aircraft, MaintenanceRecord |

### Exceptions (12)

- AirlineException (base)
- InsufficientFundsException
- InvalidPassengerDataException
- BookingNotFoundException
- InvalidBookingDataException
- InvalidBaggageDataException
- BaggageOverweightException
- AircraftOverloadException
- AircraftNotAvailableException
- PilotNotAvailableException
- InvalidLicenseException

### Summary statistics

| Metric | Value |
|---|---|
| Classes (incl. exceptions) | 50 |
| Fields | 209 |
| Behaviors | 191 |
| Associations | ~50 unique class pairs |
| Exceptions | 12 |

## Domain mapping from the transport example

| Transport variant | Airline variant |
|---|---|
| TransportCompany | Airline |
| Client | Passenger |
| Cargo / PerishableCargo | Baggage / SpecialBaggage |
| Vehicle / Truck / Van / Trailer / Machine | Aircraft / Airliner / RegionalJet / CargoPlane / GroundSupportEquipment |
| Driver / Mechanic | Pilot / Technician |
| Order / Invoice / Payment | Booking / Invoice / Payment |
| Route / GPSPosition | FlightRoute / GPSPosition |
| Warehouse / StorageUnit / StorageZone / Rack | Hangar / StorageUnit / StorageZone / Rack |
| WarehouseManager / LogisticsManager / Manager | HangarManager / OperationsManager / Dispatcher |
| TrackingSystem / Metrics / TrafficInfo | FlightTrackingSystem / Metrics / AirTrafficInfo |
| ServiceManagement, CustomerFeedback, ServiceQualityMonitor, LoyaltyProgram | unchanged |
| ExpenseTracker, ProfitAnalyzer, TaxCalculator, PerformanceMetric, FuelConsumption, Salary | unchanged |

## CI/CD

`.github/workflows/lab2-ci.yml` runs on every push/PR touching `lab2/`: restore, build,
lint (`dotnet format`), xUnit tests with code coverage (threshold 90% via coverlet.msbuild),
publishes a runnable artifact, and attaches a zip to the GitHub Releases section on tags.
