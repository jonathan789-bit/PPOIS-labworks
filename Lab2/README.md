# Lab 2: Airline Management System (C# / .NET 8)

Airline-domain variant of the transport-company lab: the transport model (clients, cargo,
vehicles, drivers, warehouses, orders) is mapped onto passengers, baggage, aircraft,
pilots, hangars and bookings.

## Build and test (Windows)

Requires the [.NET 8 SDK](https://dotnet.microsoft.com/download/dotnet/8.0) (or Visual Studio 2022 with the .NET desktop/SDK workload).

```bat
cd Lab2
dotnet build Airline.sln
dotnet test Airline.sln
dotnet run --project Airline
```

## Structure

- `Airline/` - the class library plus a demo `Program.cs`.
- `Airline.Tests/` - xUnit test suite covering validation rules and exceptions.

## Domain mapping from the transport variant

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

Exceptions: AirlineException (base), InsufficientFundsException, InvalidPassengerDataException,
BookingNotFoundException, InvalidBookingDataException, InvalidBaggageDataException,
BaggageOverweightException, AircraftOverloadException, AircraftNotAvailableException,
PilotNotAvailableException, InvalidLicenseException.
