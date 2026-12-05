namespace AirlineLab;

public enum BookingStatus { Pending, Confirmed, CheckedIn, Cancelled }

public class Booking
{
    public string BookingId { get; set; } = Guid.NewGuid().ToString("N")[..8];
    public int PassengerId { get; set; }
    public string FlightRouteId { get; set; } = "";
    public string AircraftId { get; set; } = "";
    public string SeatNumber { get; set; } = "";
    public string FareClass { get; set; } = "Economy";
    public decimal Price { get; set; }
    public BookingStatus Status { get; set; } = BookingStatus.Pending;
    public DateTime BookingDate { get; set; } = DateTime.UtcNow;
    public DateTime DepartureTime { get; set; }
    public List<string> Extras { get; } = new();

    public void Confirm()
    {
        if (Status == BookingStatus.Cancelled) throw new InvalidBookingDataException("Cancelled booking cannot be confirmed.");
        if (Price <= 0) throw new InvalidBookingDataException("Booking price must be positive.");
        Status = BookingStatus.Confirmed;
    }

    public void Cancel() => Status = BookingStatus.Cancelled;

    public void ChangeSeat(string seat)
    {
        if (string.IsNullOrWhiteSpace(seat)) throw new InvalidBookingDataException("Seat is required.");
        SeatNumber = seat;
    }

    public void CheckIn()
    {
        if (Status != BookingStatus.Confirmed) throw new InvalidBookingDataException("Only confirmed bookings can check in.");
        Status = BookingStatus.CheckedIn;
    }

    public decimal CalculateFinalPrice(decimal extrasPrice = 0) => Price * (FareClass == "Business" ? 1.5m : 1m) + extrasPrice;

    public void UpdateStatus(BookingStatus status) => Status = status;

    public string GetSummary() => $"Booking {BookingId}: {FareClass} seat {SeatNumber}, {Status}, {Price:N2}";
}

public class Invoice
{
    public string InvoiceId { get; set; } = Guid.NewGuid().ToString("N")[..8];
    public string BookingId { get; set; } = "";
    public int PassengerId { get; set; }
    public decimal Amount { get; set; }
    public DateTime IssuedDate { get; set; } = DateTime.UtcNow;
    public DateTime DueDate { get; set; } = DateTime.UtcNow.AddDays(14);
    public bool IsPaid { get; set; }

    public static Invoice Generate(Booking booking) =>
        new() { BookingId = booking.BookingId, PassengerId = booking.PassengerId, Amount = booking.Price };

    public void Send() { /* emails the invoice to the passenger */ }

    public void MarkPaid() => IsPaid = true;

    public decimal CalculateTotalWithVat(double vatRate = 0.20) => Math.Round(Amount * (decimal)(1 + vatRate), 2);
}

public class Payment
{
    public string PaymentId { get; set; } = Guid.NewGuid().ToString("N")[..8];
    public string InvoiceId { get; set; } = "";
    public int PassengerId { get; set; }
    public decimal Amount { get; set; }
    public string Method { get; set; } = "Card";
    public DateTime PaidAt { get; set; } = DateTime.UtcNow;
    public string Status { get; set; } = "Pending";

    public void Process(decimal availableFunds)
    {
        if (availableFunds < Amount) throw new InsufficientFundsException($"Funds {availableFunds:N2} are not enough to pay {Amount:N2}.");
        Status = "Completed";
    }

    public void Refund() => Status = "Refunded";

    public bool Verify() => Status is "Completed" or "Refunded" && Amount > 0;

    public string GetReceipt() => $"Payment {PaymentId}: {Amount:N2} via {Method} ({Status})";
}

public class FlightRoute
{
    public string RouteId { get; set; } = Guid.NewGuid().ToString("N")[..8];
    public string Origin { get; set; } = "";
    public string Destination { get; set; } = "";
    public double DistanceKm { get; set; }
    public TimeSpan ScheduledDuration { get; set; } = TimeSpan.FromHours(2);
    public List<GPSPosition> Waypoints { get; } = new();

    public string AssignedAircraftId { get; set; } = "";

    public TimeSpan CalculateDuration(double cruiseSpeedKmh)
    {
        if (cruiseSpeedKmh <= 0) throw new AirlineException("Cruise speed must be positive.");
        return TimeSpan.FromHours(DistanceKm / cruiseSpeedKmh);
    }

    public void AddWaypoint(GPSPosition position) => Waypoints.Add(position);

    public double EstimateFuel(double litersPerKm) => DistanceKm * litersPerKm;

    public bool IsActive() => !string.IsNullOrWhiteSpace(AssignedAircraftId);

    public string GetDescription() => $"{Origin} -> {Destination} ({DistanceKm} km)";
}

public class MaintenanceRecord
{
    public string RecordId { get; set; } = Guid.NewGuid().ToString("N")[..8];
    public string AircraftId { get; set; } = "";
    public int TechnicianId { get; set; }
    public DateTime Date { get; set; } = DateTime.UtcNow;
    public string Description { get; set; } = "";
    public decimal Cost { get; set; }
    public bool IsCompleted { get; set; }

    public void Complete() => IsCompleted = true;

    public string GetSummary() => $"Maintenance {AircraftId}: {Description}, {Cost:N2}, {(IsCompleted ? "done" : "open")}";

    public bool Validate() => !string.IsNullOrWhiteSpace(AircraftId) && !string.IsNullOrWhiteSpace(Description);
}
