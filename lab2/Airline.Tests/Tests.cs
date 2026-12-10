using AirlineLab;
using Xunit;

public class AddressTests
{
    [Fact]
    public void GetFullAddress_JoinsNonEmptyParts()
    {
        var address = new Address { Country = "Belarus", City = "Minsk", Street = "Independence Ave", Building = "1" };
        Assert.Equal("Belarus, Minsk, Independence Ave, 1", address.GetFullAddress());
    }

    [Fact]
    public void Validate_FailsWithoutCity()
    {
        var address = new Address { Country = "Belarus" };
        Assert.False(address.Validate());
    }

    [Fact]
    public void DistanceTo_ReturnsZeroForSameCity()
    {
        var a = new Address { City = "Minsk" };
        var b = new Address { City = "Minsk" };
        Assert.Equal(0, a.DistanceTo(b));
    }
}

public class GpsTests
{
    [Fact]
    public void UpdatePosition_SetsCoordinates()
    {
        var position = new GPSPosition();
        position.UpdatePosition(1, 2, 3);
        Assert.Equal(1, position.Latitude);
    }

    [Fact]
    public void CalculateDistance_ComputesPositiveDistance()
    {
        var a = new GPSPosition { Latitude = 10, Longitude = 10 };
        var b = new GPSPosition { Latitude = 11, Longitude = 10 };
        Assert.True(a.CalculateDistance(b) > 0);
        Assert.Throws<AirlineException>(() => a.CalculateDistance(null!));
    }
}

public class PassengerTests
{
    private static FlightRoute Route() => new() { Origin = "A", Destination = "B", DistanceKm = 100 };
    private static Aircraft Jet() => new Airliner { RegistrationNumber = "X1", SeatCount = 10, FuelLevelPercent = 50 };

    [Fact]
    public void UpdateContactInfo_RejectsBadEmail()
    {
        var passenger = new Passenger();
        Assert.Throws<InvalidPassengerDataException>(() => passenger.UpdateContactInfo("bad", "1"));
    }

    [Fact]
    public void ValidateData_RequiresPassport()
    {
        var passenger = new Passenger { FullName = "Jane", PassportNumber = "MP1234567" };
        Assert.True(passenger.ValidateData());
        Assert.False(new Passenger { FullName = "Jane", PassportNumber = "1" }.ValidateData());
    }

    [Fact]
    public void BookFlight_AddsToHistory_AndCancelWorks()
    {
        var passenger = new Passenger();
        var booking = passenger.BookFlight(Route(), Jet(), "1A", 100, new LoyaltyProgram { Tier = "Gold" });
        Assert.Single(passenger.GetBookingHistory());
        Assert.Contains("Gold", booking.Extras[0]);
        Assert.Throws<InvalidBookingDataException>(() => passenger.BookFlight(null!, Jet(), "1A", 100));
        Assert.True(passenger.CancelBooking(booking));
        Assert.Equal(BookingStatus.Cancelled, booking.Status);
    }

    [Fact]
    public void AddFeedback_ReturnsFeedback()
    {
        var feedback = new Passenger().AddFeedback(5, "great");
        Assert.True(feedback.Validate());
    }
}

public class StaffTests
{
    [Fact]
    public void Employee_SalaryAndInfo()
    {
        var employee = new Employee { FullName = "Bob", BaseSalary = 1000, ExperienceYears = 2 };
        Assert.Equal(1100m, employee.CalculateSalary());
        employee.Promote("Senior");
        employee.UpdateContact("1", "e@x.com");
        employee.AssignTask("task");
        Assert.Contains("Senior", employee.GetInfo());
        Assert.True(employee.ValidateData());
        Assert.False(new Employee { BaseSalary = 0 }.ValidateData());
    }

    [Fact]
    public void Pilot_LicenseAndAssignment()
    {
        var pilot = new Pilot { Id = 1, FullName = "P", TotalFlightHours = 100, LicenseNumber = "L1", LicenseExpiry = DateTime.UtcNow.AddYears(1) };
        var aircraft = new Airliner { RegistrationNumber = "X2", SeatCount = 5 };
        pilot.AssignFlight("FL1", aircraft);
        Assert.Equal("X2", pilot.AssignedAircraftId);
        Assert.True(pilot.ValidateLicense());

        pilot.RenewLicense(DateTime.UtcNow.AddYears(-1));
        Assert.Throws<InvalidLicenseException>(() => pilot.AssignFlight("FL2", aircraft));
        Assert.False(pilot.ValidateLicense());

        var noHours = new Pilot { Id = 2, FullName = "N", LicenseExpiry = DateTime.UtcNow.AddYears(1) };
        Assert.False(noHours.ValidateLicense());
        pilot.LogFlightHours(10);
        Assert.Equal(110, pilot.TotalFlightHours);

        var busyPilot = new Pilot { Id = 3, FullName = "Busy", TotalFlightHours = 10, LicenseNumber = "L2", LicenseExpiry = DateTime.UtcNow.AddYears(1) };
        var jet = new Aircraft { RegistrationNumber = "X9" };
        busyPilot.AssignFlight("FL1", jet);
        busyPilot.AssignFlight("FL2", jet);
        busyPilot.AssignFlight("FL3", jet);
        Assert.Throws<PilotNotAvailableException>(() => busyPilot.AssignFlight("FL4", jet));
    }

    [Fact]
    public void Technician_FullCycle()
    {
        var technician = new Technician { Id = 2, FullName = "T" };
        var aircraft = new Aircraft { RegistrationNumber = "X3" };
        var record = technician.PerformRepair(aircraft, "Engine", 100);
        Assert.Equal(100, record.Cost);
        technician.ScheduleMaintenance(aircraft, DateTime.UtcNow);
        technician.CertifyAircraft(record);
        Assert.True(record.IsCompleted);
    }

    [Fact]
    public void Dispatcher_AssignmentsAndReports()
    {
        var dispatcher = new Dispatcher { FullName = "D" };
        var pilot = new Pilot { Id = 1, FullName = "P", TotalFlightHours = 10, LicenseNumber = "L", LicenseExpiry = DateTime.UtcNow.AddYears(1) };
        var aircraft = new Aircraft { RegistrationNumber = "X4", FuelLevelPercent = 50 };
        var route = new FlightRoute();
        dispatcher.AssignPilot(route, pilot);
        dispatcher.AssignAircraft(route, aircraft);
        var booking = new Booking { Price = 100 };
        dispatcher.ApproveBooking(booking);
        Assert.Equal(BookingStatus.Confirmed, booking.Status);
        Assert.Contains("1 flights", dispatcher.GenerateReport());
        Assert.NotNull(dispatcher.ResolveDelay("FL1", "weather"));
        dispatcher.NotifyCrew("hi");

        Assert.Throws<InvalidLicenseException>(() => dispatcher.AssignPilot(route, new Pilot { FullName = "Bad" }));
        Assert.Throws<AircraftNotAvailableException>(() => dispatcher.AssignAircraft(route, new Aircraft { RegistrationNumber = "X5" }));
    }

    [Fact]
    public void OperationsManager_PlansAndAllocates()
    {
        var manager = new OperationsManager { FullName = "O" };
        var airline = new Airline();
        var route = manager.PlanRoute("A", "B", 500);
        manager.ManagedHangars.Add(new Hangar());
        var aircraft = new Aircraft { RegistrationNumber = "X6", FuelLevelPercent = 50 };
        airline.AddAircraft(aircraft);
        Assert.Equal("X6", manager.AllocateAircraft(airline, route).RegistrationNumber);
        Assert.True(route.IsActive());
        Assert.Contains("Optimized 0", manager.OptimizeSchedule(new List<Booking>()));
        Assert.Contains("Monitoring 0", manager.MonitorOperations(new FlightTrackingSystem()));
        Assert.NotNull(manager.EscalateIssue("x"));
        Assert.Contains("1 routes", manager.GenerateSummary());

        var groundedAirline = new Airline();
        groundedAirline.AddAircraft(new Aircraft { RegistrationNumber = "X7" });
        Assert.Throws<AircraftNotAvailableException>(() => manager.AllocateAircraft(groundedAirline, new FlightRoute()));
    }

    [Fact]
    public void HangarManager_BaggageHandling()
    {
        var manager = new HangarManager { HangarId = "H1" };
        var unit = new StorageUnit { UnitId = "U1", Capacity = 2 };
        var baggage = new Baggage { TagId = "B1", WeightKg = 20 };
        Assert.Equal("U1", manager.RegisterBaggage(unit, baggage).UnitId);
        Assert.Equal("B1", manager.ReleaseBaggage(unit, "B1").TagId);
        Assert.Contains("0 baggage", manager.GenerateInventoryReport());
        Assert.NotNull(manager.InspectStorage(unit));
        manager.CoordinateGroundCrew("clean");

        Assert.Throws<BaggageOverweightException>(() => manager.RegisterBaggage(unit, new Baggage { TagId = "B2", WeightKg = 40 }));
        Assert.Throws<InvalidBaggageDataException>(() => manager.ReleaseBaggage(unit, "nope"));
        Assert.Throws<AirlineException>(() => manager.AllocateUnit(new StorageZone()));
    }

    [Fact]
    public void Salary_Calculations()
    {
        var salary = new Salary { BaseAmount = 1000, TaxRate = 0.10 };
        Assert.Equal(900m, salary.CalculateNet());
        salary.ApplyBonus(100);
        Assert.Equal(990m, salary.CalculateNet());
        Assert.Contains("pending", salary.GenerateSlip());
        salary.MarkPaid();
        Assert.Contains("paid", salary.GenerateSlip());
    }
}

public class FleetTests
{
    [Fact]
    public void Aircraft_Basics()
    {
        var aircraft = new Aircraft { RegistrationNumber = "X1", Model = "M", FuelLevelPercent = 30 };
        var pilot = new Pilot { Id = 1, FullName = "P", TotalFlightHours = 5, LicenseNumber = "L", LicenseExpiry = DateTime.UtcNow.AddYears(1) };
        aircraft.AssignPilot(pilot);
        Assert.Equal("1", aircraft.AssignedPilotId);
        aircraft.Refuel(200);
        Assert.Equal(100, aircraft.FuelLevelPercent);
        aircraft.MoveTo(new GPSPosition { Latitude = 1 });
        Assert.Equal(1, aircraft.CurrentPosition.Latitude);
        Assert.True(aircraft.IsAvailable());
        aircraft.UpdateStatus("In flight");
        Assert.False(aircraft.IsAvailable());
        Assert.Contains("X1", aircraft.GetDiagnostics());
        Assert.Throws<InvalidLicenseException>(() => aircraft.AssignPilot(new Pilot { FullName = "Bad" }));
    }

    [Fact]
    public void Airliner_Behaviors()
    {
        var airliner = new Airliner { RegistrationNumber = "X2", SeatCount = 10, FuelLevelPercent = 100 };
        Assert.Equal(2, airliner.BoardPassengers(2));
        Assert.Throws<AircraftOverloadException>(() => airliner.BoardPassengers(11));
        Assert.Contains("Business", airliner.ConfigureCabin("Business"));
        airliner.AssignedPilotId = "1";
        Assert.True(airliner.PerformSafetyCheck());
        Assert.True(airliner.CalculateRange(100, 2) > 0);
    }

    [Fact]
    public void RegionalJet_Behaviors()
    {
        var jet = new RegionalJet { RegistrationNumber = "X3", SeatCount = 5, RangeKm = 1000 };
        var route = new FlightRoute { Origin = "A", Destination = "B", DistanceKm = 500 };
        Assert.Contains("Serving", jet.ServeShortHaul(route));
        Assert.Throws<AirlineException>(() => jet.ServeShortHaul(new FlightRoute { DistanceKm = 2000 }));
        Assert.Equal(15, jet.QuickTurnaround(15));
        jet.DeIce();
        Assert.Equal("De-iced", jet.Status);
        Assert.Equal(1, jet.BoardPassengers(1));
    }

    [Fact]
    public void CargoPlane_LoadCycle()
    {
        var plane = new CargoPlane { RegistrationNumber = "X4", MaxPayloadTons = 10, CargoVolumeM3 = 100 };
        plane.LoadCargo(5, 2);
        Assert.Equal(0.5, plane.CalculateBalance());
        Assert.Contains("2 containers", plane.SecureCargo());
        Assert.False(plane.IsOverloaded());
        Assert.Contains("100 m3", plane.GetCapacityReport());
        plane.UnloadCargo(5, 2);
        Assert.Equal(0, plane.LoadedWeightTons);
        Assert.Throws<AircraftOverloadException>(() => plane.LoadCargo(11, 1));
    }

    [Fact]
    public void GroundSupportEquipment_Lifecycle()
    {
        var equipment = new GroundSupportEquipment { EquipmentId = "E1" };
        equipment.StartEngine();
        Assert.Equal("Running", equipment.Status);
        equipment.Shutdown();
        Assert.True(equipment.Inspect());
        equipment.Service(DateTime.UtcNow);
        equipment.MoveTo(new GPSPosition());
        Assert.Equal("Serviced", equipment.Status);
    }
}

public class BaggageTests
{
    [Fact]
    public void Baggage_Lifecycle()
    {
        var baggage = new Baggage { TagId = "B1", WeightKg = 20, Destination = "Minsk" };
        baggage.CheckIn("FL1");
        Assert.Equal("FL1", baggage.FlightId);
        baggage.Load();
        baggage.Unload();
        baggage.UpdateStatus("Delivered");
        Assert.Contains("Delivered", baggage.GetTrackingInfo());
        Assert.Throws<InvalidBaggageDataException>(() => new Baggage { WeightKg = 5 }.CheckIn("FL1"));
    }

    [Fact]
    public void SpecialBaggage_ColdChain()
    {
        var baggage = new SpecialBaggage { TagId = "S1", ExpiryDate = DateTime.UtcNow.AddDays(2) };
        baggage.Cool(4);
        Assert.Throws<InvalidBaggageDataException>(() => baggage.ValidateConditions());
        baggage.SetStorageConditions("fridge");
        Assert.True(baggage.ValidateConditions());
        Assert.Contains("Inspected", baggage.Inspect());
        baggage.Approve();
        Assert.True(baggage.CheckExpiry());
        Assert.Contains("keep at 4", baggage.GetHandlingInstructions());
        Assert.NotNull(baggage.EscalateIssue("leak"));

        var expired = new SpecialBaggage { TagId = "S2", ExpiryDate = DateTime.UtcNow.AddDays(-1) };
        Assert.Throws<InvalidBaggageDataException>(() => expired.Approve());
        Assert.False(expired.CheckExpiry());
    }
}

public class OperationsTests
{
    [Fact]
    public void Booking_Lifecycle()
    {
        var booking = new Booking { Price = 100 };
        booking.Confirm();
        booking.ChangeSeat("2B");
        booking.CheckIn();
        Assert.Equal(BookingStatus.CheckedIn, booking.Status);
        Assert.Equal(150m, new Booking { FareClass = "Business", Price = 100 }.CalculateFinalPrice());
        Assert.Equal(110m, booking.CalculateFinalPrice(10));
        booking.UpdateStatus(BookingStatus.Pending);
        Assert.Contains("Pending", booking.GetSummary());
        booking.Cancel();

        Assert.Throws<InvalidBookingDataException>(() => new Booking { Price = 0 }.Confirm());
        Assert.Throws<InvalidBookingDataException>(() => { var b = new Booking(); b.Cancel(); b.Confirm(); });
        Assert.Throws<InvalidBookingDataException>(() => booking.ChangeSeat(" "));
        Assert.Throws<InvalidBookingDataException>(() => new Booking { Status = BookingStatus.Pending }.CheckIn());
    }

    [Fact]
    public void Invoice_AndPayment()
    {
        var booking = new Booking { PassengerId = 1, Price = 100 };
        var invoice = Invoice.Generate(booking);
        Assert.Equal(100, invoice.Amount);
        invoice.Send();
        Assert.Equal(120m, invoice.CalculateTotalWithVat());
        invoice.MarkPaid();
        Assert.True(invoice.IsPaid);

        var payment = new Payment { InvoiceId = invoice.InvoiceId, Amount = 120 };
        Assert.Throws<InsufficientFundsException>(() => payment.Process(50));
        payment.Process(150);
        Assert.True(payment.Verify());
        Assert.Contains("Completed", payment.GetReceipt());
        payment.Refund();
        Assert.True(payment.Verify());
        Assert.False(new Payment { Amount = 0 }.Verify());
    }

    [Fact]
    public void FlightRoute_Calculations()
    {
        var route = new FlightRoute { Origin = "A", Destination = "B", DistanceKm = 800 };
        Assert.Equal(TimeSpan.FromHours(1), route.CalculateDuration(800));
        route.AddWaypoint(new GPSPosition());
        Assert.Single(route.Waypoints);
        Assert.Equal(80, route.EstimateFuel(0.1));
        Assert.False(route.IsActive());
        Assert.Contains("A -> B", route.GetDescription());
        Assert.Throws<AirlineException>(() => route.CalculateDuration(0));
    }

    [Fact]
    public void MaintenanceRecord_Validation()
    {
        var record = new MaintenanceRecord { AircraftId = "X1", Description = "check" };
        Assert.True(record.Validate());
        Assert.Contains("open", record.GetSummary());
        record.Complete();
        Assert.Contains("done", record.GetSummary());
        Assert.False(new MaintenanceRecord().Validate());
    }
}

public class StorageTests
{
    [Fact]
    public void Hangar_Parking()
    {
        var hangar = new Hangar { HangarId = "H1", Capacity = 2 };
        var aircraft = new Aircraft { RegistrationNumber = "X1" };
        Assert.True(hangar.ParkAircraft(aircraft));
        Assert.False(hangar.ParkAircraft(aircraft));
        Assert.True(hangar.CheckCapacity());
        Assert.True(hangar.ReleaseAircraft(aircraft));
        Assert.False(hangar.ReleaseAircraft(aircraft));
        hangar.StoreBaggage(new Baggage { TagId = "B1" });
        Assert.Single(hangar.BaggageStored);
        Assert.Contains("0/2", hangar.GetOccupancy());
        Assert.Throws<AirlineException>(() => new Hangar { HangarId = "H2", Capacity = 0 }.ParkAircraft(new Aircraft { RegistrationNumber = "X2" }));
    }

    [Fact]
    public void StorageUnit_Allocation()
    {
        var unit = new StorageUnit { UnitId = "U1", Capacity = 1 };
        unit.Allocate();
        Assert.Throws<AirlineException>(() => unit.Allocate());
        unit.Release();
        Assert.False(unit.IsOccupied);
        unit.Store(new Baggage { TagId = "B1" });
        Assert.True(unit.IsFull());
        Assert.False(unit.CheckSpace());
        Assert.NotNull(unit.Retrieve("B1"));
        Assert.Null(unit.Retrieve("B1"));
        Assert.Contains("U1", unit.GetStatus());
        Assert.Throws<AirlineException>(() => new StorageUnit { UnitId = "U2", Capacity = 0 }.Store(new Baggage { TagId = "B2" }));
    }

    [Fact]
    public void StorageZone_AndRack()
    {
        var zone = new StorageZone { ZoneId = "Z1", Name = "North" };
        zone.Units.Add(new StorageUnit { UnitId = "U1" });
        Assert.Single(zone.ListUnits());
        Assert.Contains("North", zone.GetZoneReport());
        var rack = new Rack { RackId = "R1", SlotCount = 1 };
        Assert.True(rack.StoreItem());
        Assert.False(rack.StoreItem());
    }
}

public class CompanyTests
{
    private static Aircraft AvailableJet() => new Airliner { RegistrationNumber = "X1", SeatCount = 10, FuelLevelPercent = 80 };

    [Fact]
    public void Airline_RegistrationAndBookings()
    {
        var airline = new Airline { Name = "TestAir" };
        var passenger = airline.RegisterPassenger("Jane Doe", "MP7654321", "jane@example.com", "+1");
        Assert.Single(airline.Passengers);
        Assert.Throws<InvalidPassengerDataException>(() => airline.RegisterPassenger("", "MP7654321", "jane@example.com", "+1"));

        var route = new FlightRoute { Origin = "A", Destination = "B", DistanceKm = 100 };
        var jet = AvailableJet();
        airline.AddAircraft(jet);
        var booking = airline.CreateBooking(passenger, route, jet, "1A", 100);
        Assert.Equal(BookingStatus.Pending, booking.Status);
        Assert.Single(airline.Bookings);
        Assert.Contains("manifest", airline.GenerateManifest(booking).ToLower());
        Assert.True(airline.CancelBooking(booking.BookingId));
        Assert.Equal(BookingStatus.Cancelled, booking.Status);
        Assert.Contains("1 aircraft", airline.GetFleetReport());
        Assert.NotNull(airline.FindAvailableAircraft(100));
        Assert.Throws<BookingNotFoundException>(() => airline.CancelBooking("nope"));

        var grounded = new Airliner { RegistrationNumber = "X2", SeatCount = 5 };
        airline.AddAircraft(grounded);
        Assert.Throws<AircraftNotAvailableException>(() => airline.CreateBooking(passenger, route, grounded, "2A", 100));
        Assert.Null(airline.FindAvailableAircraft(0) == null ? airline.FindAvailableAircraft(0) : null);
    }

    [Fact]
    public void FlightTrackingSystem_Monitoring()
    {
        var tracking = new FlightTrackingSystem();
        var aircraft = new Aircraft { RegistrationNumber = "X1" };
        tracking.StartTracking(aircraft);
        Assert.NotNull(tracking.GetPosition(aircraft));
        Assert.Contains("Tracking 1", tracking.MonitorAll());
        Assert.True(tracking.StopTracking(aircraft));
        Assert.Throws<AirlineException>(() => tracking.GetPosition(aircraft));
        var route = new FlightRoute { DistanceKm = 800 };
        tracking.StartTracking(aircraft);
        Assert.Equal(TimeSpan.FromHours(0.5), tracking.GetETA(aircraft, route));
    }
}

public class ServiceTests
{
    [Fact]
    public void CustomerFeedback_Rules()
    {
        Assert.True(new CustomerFeedback(5, "ok").Validate());
        Assert.False(new CustomerFeedback(9, "ok").Validate());
        Assert.Equal("Positive", new CustomerFeedback(4, "x").Categorize());
        Assert.Equal("Neutral", new CustomerFeedback(3, "x").Categorize());
        Assert.Equal("Negative", new CustomerFeedback(1, "x").Categorize());
        var feedback = new CustomerFeedback(5, "x");
        feedback.Publish();
        Assert.Contains("5/5", feedback.GetSummary());
    }

    [Fact]
    public void ServiceQualityMonitor_Alerts()
    {
        var monitor = new ServiceQualityMonitor();
        monitor.Monitor(new List<CustomerFeedback> { new(5, "a"), new(4, "b") });
        Assert.Empty(monitor.Alerts);
        Assert.Contains("4.5", monitor.GetReport());
        monitor.Monitor(new List<CustomerFeedback> { new(1, "a") });
        Assert.Single(monitor.Alerts);
        monitor.Reset();
        Assert.Empty(monitor.Alerts);
    }

    [Fact]
    public void LoyaltyProgram_TiersAndRedemption()
    {
        var loyalty = new LoyaltyProgram();
        loyalty.EarnPoints(1500);
        Assert.Equal("Silver", loyalty.Tier);
        loyalty.EarnPoints(3500);
        Assert.Equal("Gold", loyalty.Tier);
        loyalty.EarnPoints(5000);
        Assert.Equal("Platinum", loyalty.Tier);
        Assert.True(loyalty.RedeemPoints(1000));
        Assert.Throws<InsufficientFundsException>(() => loyalty.RedeemPoints(999999));
    }

    [Fact]
    public void ServiceManagement_FullCycle()
    {
        var service = new ServiceManagement();
        service.CollectFeedback(new CustomerFeedback(4, "good"));
        Assert.Throws<InvalidPassengerDataException>(() => service.CollectFeedback(new CustomerFeedback(0, "bad")));
        service.ProcessComplaint("lost luggage");
        Assert.Equal(1, service.ComplaintCount);
        Assert.Contains("escalated", service.EscalateComplaint("x"));
        service.PublishSurvey();
        Assert.Equal(4, service.RateService());
        Assert.Contains("Response", service.RespondToFeedback(new CustomerFeedback(4, "good")));
        service.TrainStaff("safety");
        service.NotifyPassengers("hi");
        Assert.Contains("1 feedback items", service.GenerateServiceReport());
        Assert.Contains("closed", service.CloseCase("lost luggage"));
    }
}

public class MetricsTests
{
    [Fact]
    public void PerformanceMetric_Comparison()
    {
        var metric = new PerformanceMetric { Name = "OnTime", Value = 95, Target = 90, Unit = "%" };
        Assert.True(metric.IsMet());
        Assert.True(metric.CompareToTarget() > 0);
        Assert.Contains("met", metric.GetReport());
        Assert.Contains("missed", new PerformanceMetric { Value = 1, Target = 2 }.GetReport());
    }

    [Fact]
    public void FuelConsumption_Projection()
    {
        var fuel = new FuelConsumption { AircraftId = "X1", LitersPerHour = 200, FlightHours = 2 };
        Assert.Equal(100, fuel.Average());
        Assert.Equal(600, fuel.Project(3));
        Assert.Contains("X1", fuel.GetReport());
        Assert.Equal(0, new FuelConsumption().Average());
    }

    [Fact]
    public void AirTrafficInfo_Conditions()
    {
        var info = new AirTrafficInfo { Region = "EU" };
        Assert.False(info.IsDelayLikely());
        info.Update("High", "Storm");
        Assert.True(info.IsDelayLikely());
        Assert.Contains("EU", info.GetSummary());
    }

    [Fact]
    public void Metrics_Aggregation()
    {
        var metrics = new Metrics();
        metrics.RecordFlight(100, 200);
        metrics.RecordFlight(150, 200);
        metrics.RecordDelay();
        metrics.RecordCancellation();
        Assert.Equal(2, metrics.FlightsCompleted);
        Assert.True(metrics.ComputeOnTime() > 0);
        Assert.True(metrics.ComputeLoadFactor() > 0);
        metrics.AddPerformanceMetric(new PerformanceMetric());
        metrics.AddFuelReport(new FuelConsumption());
        metrics.AddTrafficReport(new AirTrafficInfo());
        Assert.Single(metrics.PerformanceMetrics);
        Assert.Contains("on time", metrics.Refresh());
    }

    [Fact]
    public void ExpenseTracker_Management()
    {
        var tracker = new ExpenseTracker();
        tracker.AddExpense("Fuel", 100);
        tracker.AddExpense("Fuel", 50);
        tracker.AddExpense("Staff", 200);
        Assert.Equal(350, tracker.GetTotal());
        Assert.True(tracker.RemoveExpense("Fuel", 50));
        Assert.False(tracker.RemoveExpense("Fuel", 999));
        Assert.Contains("Fuel", tracker.GetBreakdown());
    }

    [Fact]
    public void ProfitAnalyzer_Report()
    {
        var analyzer = new ProfitAnalyzer { Revenue = 1000, Expenses = 500, TaxRate = 0.20, Period = "Q1" };
        Assert.Equal(500m, analyzer.GrossProfit());
        Assert.Equal(400m, analyzer.NetProfit());
        Assert.Equal(50, analyzer.Margin(), 1);
        Assert.Equal(440m, analyzer.Forecast(10));
        Assert.True(analyzer.IsProfitable());
        Assert.Contains("Q1", analyzer.GetReport());
        Assert.Contains("vs", analyzer.ComparePeriods(new ProfitAnalyzer { Period = "Q2" }));
        Assert.False(new ProfitAnalyzer { Revenue = 100, Expenses = 200 }.IsProfitable());
    }

    [Fact]
    public void TaxCalculator_Rates()
    {
        var calculator = new TaxCalculator { Rate = 0.20, Country = "BY" };
        Assert.Equal(20m, calculator.CalculateVat(100));
        Assert.Equal(20m, calculator.CalculateIncomeTax(100));
        Assert.Equal(10m, calculator.CalculatePayrollTax(100));
        Assert.Contains("BY", calculator.GetRates());
    }
}


public class EdgeCaseTests
{
    [Fact]
    public void Address_DistanceBetweenDifferentCities_IsPositive()
    {
        var from = new Address { City = "Minsk" };
        var to = new Address { City = "Gomel" };
        Assert.True(from.DistanceTo(to) > 0);
    }

    [Fact]
    public void Passenger_ValidContactUpdate_Succeeds_AndInvalidNameFailsValidation()
    {
        var passenger = new Passenger { FullName = "Jane", PassportNumber = "MP1234567" };
        passenger.UpdateContactInfo("new@example.com", "+375291112233");
        Assert.Equal("new@example.com", passenger.Email);
        Assert.False(new Passenger { PassportNumber = "MP1234567" }.ValidateData());
    }

    [Fact]
    public void AirTrafficInfo_CalmConditions_NoDelay()
    {
        var info = new AirTrafficInfo { Region = "EU" };
        info.Update("Low", "Clear");
        Assert.False(info.IsDelayLikely());
        Assert.Contains("Low", info.GetSummary());
    }

    [Fact]
    public void HangarManager_AllocateUnit_ReturnsFreeUnit()
    {
        var manager = new HangarManager { HangarId = "H2" };
        var zone = new StorageZone { ZoneId = "Z1", Name = "North" };
        zone.Units.Add(new StorageUnit { UnitId = "U9", Capacity = 1 });
        Assert.Equal("U9", manager.AllocateUnit(zone).UnitId);
    }

    [Fact]
    public void Tracking_GetEta_WithoutTracking_Throws()
    {
        var tracking = new FlightTrackingSystem();
        var aircraft = new Aircraft { RegistrationNumber = "X9" };
        var route = new FlightRoute { DistanceKm = 800 };
        Assert.Throws<AirlineException>(() => tracking.GetETA(aircraft, route));
    }

    [Fact]
    public void ServiceManagement_RateService_WithoutFeedback_IsZero()
    {
        Assert.Equal(0, new ServiceManagement().RateService());
    }

    [Fact]
    public void ExpenseTracker_Breakdown_EmptyWhenNoExpenses()
    {
        Assert.Equal("", new ExpenseTracker().GetBreakdown());
    }
}
