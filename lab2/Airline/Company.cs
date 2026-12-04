namespace AirlineLab;

public class Airline
{
    public string CompanyId { get; set; } = "";
    public string Name { get; set; } = "";
    public List<Aircraft> Fleet { get; } = new();
    public List<Employee> Crew { get; } = new();
    public List<Booking> Bookings { get; } = new();
    public List<Passenger> Passengers { get; } = new();

    public Passenger RegisterPassenger(string fullName, string passport, string email, string phone)
    {
        var passenger = new Passenger { Id = Passengers.Count + 1, FullName = fullName, PassportNumber = passport, Email = email, Phone = phone };
        if (!passenger.ValidateData()) throw new InvalidPassengerDataException($"Invalid passenger data for '{fullName}'.");
        Passengers.Add(passenger);
        return passenger;
    }

    public void AddAircraft(Aircraft aircraft) => Fleet.Add(aircraft);

    public Booking CreateBooking(Passenger passenger, FlightRoute route, Aircraft aircraft, string seat, decimal price, LoyaltyProgram? loyalty = null)
    {
        if (!aircraft.IsAvailable()) throw new AircraftNotAvailableException($"{aircraft.RegistrationNumber} is not available.");
        var booking = passenger.BookFlight(route, aircraft, seat, price, loyalty);
        Bookings.Add(booking);
        return booking;
    }

    public bool CancelBooking(string bookingId)
    {
        var booking = Bookings.FirstOrDefault(b => b.BookingId == bookingId)
            ?? throw new BookingNotFoundException($"Booking {bookingId} not found.");
        booking.Cancel();
        return true;
    }

    public string GenerateManifest(Booking booking) =>
        $"Manifest: passenger {booking.PassengerId}, seat {booking.SeatNumber}, flight {booking.FlightRouteId}";

    public string GetFleetReport() => $"Fleet: {Fleet.Count} aircraft, {Fleet.Count(a => a.IsAvailable())} available";

    public Aircraft? FindAvailableAircraft(double minRangeKm) =>
        Fleet.FirstOrDefault(a => a.IsAvailable());
}

public class FlightTrackingSystem
{
    public List<Aircraft> TrackedAircraft { get; } = new();
    public DateTime LastUpdated { get; set; } = DateTime.UtcNow;

    public void StartTracking(Aircraft aircraft) { TrackedAircraft.Add(aircraft); LastUpdated = DateTime.UtcNow; }

    public bool StopTracking(Aircraft aircraft) => TrackedAircraft.RemoveAll(a => a.RegistrationNumber == aircraft.RegistrationNumber) > 0;

    public GPSPosition GetPosition(Aircraft aircraft) =>
        TrackedAircraft.FirstOrDefault(a => a.RegistrationNumber == aircraft.RegistrationNumber)?.CurrentPosition
        ?? throw new AirlineException($"Aircraft {aircraft.RegistrationNumber} is not tracked.");

    public TimeSpan GetETA(Aircraft aircraft, FlightRoute route)
    {
        _ = GetPosition(aircraft);
        var remainingKm = route.DistanceKm * 0.5; // simplistic remaining distance model
        return TimeSpan.FromHours(remainingKm / 800.0);
    }

    public string MonitorAll() => $"Tracking {TrackedAircraft.Count} aircraft, last update {LastUpdated:HH:mm:ss} UTC";
}
