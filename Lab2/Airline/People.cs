namespace AirlineLab;

public class Passenger
{
    public int Id { get; set; }
    public string FullName { get; set; } = "";
    public string Email { get; set; } = "";
    public string Phone { get; set; } = "";
    public string PassportNumber { get; set; } = "";
    public string LoyaltyCardNumber { get; set; } = "";
    public DateTime DateRegistered { get; set; } = DateTime.UtcNow;

    private readonly List<Booking> _bookings = new();

    public void UpdateContactInfo(string email, string phone)
    {
        if (string.IsNullOrWhiteSpace(email) || !email.Contains('@'))
            throw new InvalidPassengerDataException("Invalid email.");
        Email = email; Phone = phone;
    }

    public bool ValidateData() => !string.IsNullOrWhiteSpace(FullName) && PassportNumber.Length >= 6;

    public Booking BookFlight(FlightRoute route, Aircraft aircraft, string seat, decimal price, LoyaltyProgram? loyalty = null)
    {
        var booking = new Booking
        {
            PassengerId = Id,
            FlightRouteId = route?.RouteId ?? throw new InvalidBookingDataException("Route is required."),
            AircraftId = aircraft?.RegistrationNumber ?? throw new InvalidBookingDataException("Aircraft is required."),
            SeatNumber = seat,
            Price = price
        };
        if (loyalty != null) booking.Extras.Add($"Loyalty:{loyalty.Tier}");
        _bookings.Add(booking);
        return booking;
    }

    public bool CancelBooking(Booking booking)
    {
        booking.Status = BookingStatus.Cancelled;
        return true;
    }

    public IReadOnlyList<Booking> GetBookingHistory() => _bookings.AsReadOnly();

    public CustomerFeedback AddFeedback(int rating, string comment) => new(rating, comment);
}

public class Employee
{
    public int Id { get; set; }
    public string FullName { get; set; } = "";
    public string Position { get; set; } = "";
    public DateTime HireDate { get; set; } = DateTime.UtcNow;
    public decimal BaseSalary { get; set; }
    public int ExperienceYears { get; set; }
    public string ContactPhone { get; set; } = "";
    public string Email { get; set; } = "";

    public decimal CalculateSalary() => BaseSalary + ExperienceYears * 50m;
    public void Promote(string newPosition) => Position = newPosition;
    public void UpdateContact(string phone, string email) { ContactPhone = phone; Email = email; }
    public void AssignTask(string task) { /* logged by derived staff */ }
    public string GetInfo() => $"{FullName} ({Position}, {ExperienceYears} y)";
    public bool ValidateData() => !string.IsNullOrWhiteSpace(FullName) && BaseSalary > 0;
}

public class Pilot : Employee
{
    public string LicenseNumber { get; set; } = "";
    public DateTime LicenseExpiry { get; set; }
    public int TotalFlightHours { get; set; }
    public double Rating { get; set; }
    public string AssignedAircraftId { get; set; } = "";

    private readonly List<string> _assignedFlightIds = new();

    public void AssignFlight(string flightId, Aircraft aircraft)
    {
        if (!IsLicenseValid()) throw new InvalidLicenseException($"License {LicenseNumber} expired.");
        if (!IsAvailable()) throw new PilotNotAvailableException($"{FullName} is not available.");
        _assignedFlightIds.Add(flightId);
        AssignedAircraftId = aircraft.RegistrationNumber;
    }

    public bool IsAvailable() => _assignedFlightIds.Count < 3;

    public void RenewLicense(DateTime newExpiry) => LicenseExpiry = newExpiry;

    public void LogFlightHours(int hours) => TotalFlightHours += hours;

    public bool IsLicenseValid() => LicenseExpiry > DateTime.UtcNow && !string.IsNullOrWhiteSpace(LicenseNumber);

    public bool ValidateLicense() => IsLicenseValid() && TotalFlightHours > 0;
}

public class Technician : Employee
{
    public string Specialization { get; set; } = "";
    public string CertificationLevel { get; set; } = "";

    public MaintenanceRecord InspectAircraft(Aircraft aircraft, string description) =>
        new() { AircraftId = aircraft.RegistrationNumber, Description = description, TechnicianId = Id };

    public MaintenanceRecord PerformRepair(Aircraft aircraft, string description, decimal cost)
    {
        var record = InspectAircraft(aircraft, description);
        record.Cost = cost;
        return record;
    }

    public void ScheduleMaintenance(Aircraft aircraft, DateTime date) => aircraft.LastMaintenanceDate = date;

    public void CertifyAircraft(MaintenanceRecord record) => record.IsCompleted = true;
}

public class Dispatcher : Employee
{
    public string Shift { get; set; } = "Day";
    public int AccessLevel { get; set; } = 1;
    public List<string> ManagedFlightIds { get; } = new();
    public List<Pilot> Crew { get; } = new();
    public List<Aircraft> AssignedFleet { get; } = new();

    public void AssignPilot(FlightRoute route, Pilot pilot)
    {
        if (!pilot.ValidateLicense()) throw new InvalidLicenseException($"Pilot {pilot.FullName} has no valid license.");
        Crew.Add(pilot);
    }

    public void AssignAircraft(FlightRoute route, Aircraft aircraft)
    {
        if (!aircraft.IsAvailable()) throw new AircraftNotAvailableException($"{aircraft.RegistrationNumber} is not available.");
        AssignedFleet.Add(aircraft);
    }

    public Booking ApproveBooking(Booking booking)
    {
        booking.Status = BookingStatus.Confirmed;
        ManagedFlightIds.Add(booking.BookingId);
        return booking;
    }

    public string ResolveDelay(string flightId, string reason) => $"Flight {flightId}: delay resolved ({reason})";

    public string GenerateReport() => $"Dispatcher {FullName} manages {ManagedFlightIds.Count} flights, {Crew.Count} pilots.";

    public void NotifyCrew(string message) { /* sends notification to all crew members */ }
}

public class OperationsManager : Employee
{
    public string Region { get; set; } = "";
    public List<FlightRoute> ManagedRoutes { get; } = new();
    public List<Hangar> ManagedHangars { get; } = new();

    public FlightRoute PlanRoute(string origin, string destination, double distanceKm)
    {
        var route = new FlightRoute { Origin = origin, Destination = destination, DistanceKm = distanceKm };
        ManagedRoutes.Add(route);
        return route;
    }

    public string OptimizeSchedule(List<Booking> bookings) =>
        $"Optimized {bookings.Count(b => b.Status == BookingStatus.Confirmed)} confirmed bookings.";

    public Aircraft AllocateAircraft(Airline airline, FlightRoute route)
    {
        var aircraft = airline.FindAvailableAircraft(route.DistanceKm)
            ?? throw new AircraftNotAvailableException("No available aircraft for the route.");
        route.AssignedAircraftId = aircraft.RegistrationNumber;
        return aircraft;
    }

    public string MonitorOperations(FlightTrackingSystem tracking) => $"Monitoring {tracking.TrackedAircraft.Count} aircraft.";

    public string EscalateIssue(string issue) => $"Issue escalated: {issue}";

    public string GenerateSummary() => $"{ManagedRoutes.Count} routes, {ManagedHangars.Count} hangars under management.";
}

public class HangarManager : Employee
{
    public string HangarId { get; set; } = "";
    public List<Baggage> ManagedBaggage { get; } = new();
    public List<StorageUnit> ManagedUnits { get; } = new();
    public string GroundCrewPhone { get; set; } = "";

    public StorageUnit RegisterBaggage(StorageUnit unit, Baggage baggage)
    {
        if (baggage.WeightKg > 32) throw new BaggageOverweightException($"Baggage {baggage.TagId} exceeds 32 kg.");
        unit.Store(baggage);
        ManagedBaggage.Add(baggage);
        return unit;
    }

    public Baggage ReleaseBaggage(StorageUnit unit, string tagId)
    {
        var baggage = unit.Retrieve(tagId) ?? throw new InvalidBaggageDataException($"Baggage {tagId} not found.");
        ManagedBaggage.RemoveAll(b => b.TagId == tagId);
        return baggage;
    }

    public StorageUnit AllocateUnit(StorageZone zone)
    {
        var unit = zone.Units.FirstOrDefault(u => !u.IsOccupied)
            ?? throw new AirlineException("No free storage units in zone.");
        ManagedUnits.Add(unit);
        return unit;
    }

    public string InspectStorage(StorageUnit unit) => unit.GetStatus();

    public string GenerateInventoryReport() =>
        $"Hangar {HangarId}: {ManagedBaggage.Count} baggage items, {ManagedUnits.Count(u => u.IsOccupied)}/{ManagedUnits.Count} units occupied.";

    public void CoordinateGroundCrew(string instruction) { /* dispatches ground crew */ }
}

public class Salary
{
    public int EmployeeId { get; set; }
    public decimal BaseAmount { get; set; }
    public decimal Bonus { get; set; }
    public double TaxRate { get; set; } = 0.13;
    public string Currency { get; set; } = "USD";
    public DateTime PeriodStart { get; set; }
    public DateTime PeriodEnd { get; set; }
    public bool IsPaid { get; set; }

    public decimal CalculateNet() => Math.Round((BaseAmount + Bonus) * (decimal)(1 - TaxRate), 2);
    public void ApplyBonus(decimal amount) => Bonus += amount;
    public void MarkPaid() => IsPaid = true;
    public string GenerateSlip() => $"Salary for employee {EmployeeId}: {CalculateNet():N2} {Currency} {(IsPaid ? "(paid)" : "(pending)")}";
}
