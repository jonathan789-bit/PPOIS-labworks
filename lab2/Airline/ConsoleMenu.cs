using System.Diagnostics.CodeAnalysis;

namespace AirlineLab;

/// <summary>Console interface for the airline domain. Contains no domain logic itself.</summary>
[ExcludeFromCodeCoverage]
public class ConsoleMenu
{
    private readonly Airline _airline = new() { CompanyId = "AL-001", Name = "SkyLine Airways" };
    private readonly ServiceManagement _service = new();
    private readonly Metrics _metrics = new();
    private readonly List<FlightRoute> _routes = new();
    private readonly List<Passenger> _passengers = new();

    public void Run()
    {
        Seed();
        while (true)
        {
            DisplayMenu();
            var choice = Console.ReadLine()?.Trim();
            if (choice == "0") return;
            HandleChoice(choice ?? "");
        }
    }

    private void Seed()
    {
        var jet = new Airliner { RegistrationNumber = "EW-111AA", Model = "B737-800", Capacity = 180, SeatCount = 180, MaxTakeoffWeightTons = 79 };
        jet.Refuel(80);
        _airline.AddAircraft(jet);
        _airline.Crew.Add(new Pilot { Id = 1, FullName = "Ivan Ivanov", BaseSalary = 4000, LicenseNumber = "PL-777", LicenseExpiry = DateTime.UtcNow.AddYears(2), TotalFlightHours = 3500 });
        _routes.Add(new FlightRoute { Origin = "Minsk", Destination = "Warsaw", DistanceKm = 480 });
    }

    private static void DisplayMenu()
    {
        Console.WriteLine();
        Console.WriteLine("=== SkyLine Airways ===");
        Console.WriteLine("1. Register passenger");
        Console.WriteLine("2. Add aircraft");
        Console.WriteLine("3. Add flight route");
        Console.WriteLine("4. Create booking");
        Console.WriteLine("5. Confirm booking");
        Console.WriteLine("6. Cancel booking");
        Console.WriteLine("7. Process payment for booking");
        Console.WriteLine("8. Check in baggage");
        Console.WriteLine("9. Park aircraft in hangar");
        Console.WriteLine("10. Perform maintenance");
        Console.WriteLine("11. Add customer feedback");
        Console.WriteLine("12. Record completed flight (metrics)");
        Console.WriteLine("13. Finance report");
        Console.WriteLine("14. Fleet report");
        Console.WriteLine("0. Exit");
        Console.Write("Choose an option: ");
    }

    public void HandleChoice(string choice)
    {
        try
        {
            var handled = true;
            switch (choice)
            {
                case "1": RegisterPassenger(); break;
                case "2": AddAircraft(); break;
                case "3": AddRoute(); break;
                case "4": CreateBooking(); break;
                case "5": ConfirmBooking(); break;
                case "6": CancelBooking(); break;
                case "7": ProcessPayment(); break;
                case "8": CheckInBaggage(); break;
                case "9": ParkAircraft(); break;
                case "10": PerformMaintenance(); break;
                case "11": AddFeedback(); break;
                case "12": RecordFlight(); break;
                case "13": FinanceReport(); break;
                case "14": Console.WriteLine(_airline.GetFleetReport()); break;
                default: handled = false; Console.WriteLine("Unknown option."); break;
            }
            if (handled) Console.WriteLine("Done.");
        }
        catch (AirlineException ex)
        {
            Console.WriteLine($"Error: {ex.Message}");
        }
    }

    private void RegisterPassenger()
    {
        Console.Write("Full name: ");
        var name = Console.ReadLine() ?? "";
        Console.Write("Passport: ");
        var passport = Console.ReadLine() ?? "";
        Console.Write("Email: ");
        var email = Console.ReadLine() ?? "";
        Console.Write("Phone: ");
        var phone = Console.ReadLine() ?? "";
        var passenger = _airline.RegisterPassenger(name, passport, email, phone);
        _passengers.Add(passenger);
        Console.WriteLine($"Registered passenger #{passenger.Id} {passenger.FullName}");
    }

    private void AddAircraft()
    {
        Console.Write("Registration number: ");
        var reg = Console.ReadLine() ?? "";
        Console.Write("Model: ");
        var model = Console.ReadLine() ?? "";
        Console.Write("Seat count: ");
        var seats = int.Parse(Console.ReadLine() ?? "0");
        var aircraft = new Airliner { RegistrationNumber = reg, Model = model, SeatCount = seats, Capacity = seats, MaxTakeoffWeightTons = 80 };
        _airline.AddAircraft(aircraft);
        Console.WriteLine($"Added aircraft {reg}");
    }

    private void AddRoute()
    {
        Console.Write("Origin: ");
        var origin = Console.ReadLine() ?? "";
        Console.Write("Destination: ");
        var destination = Console.ReadLine() ?? "";
        Console.Write("Distance km: ");
        var distance = double.Parse(Console.ReadLine() ?? "0");
        _routes.Add(new FlightRoute { Origin = origin, Destination = destination, DistanceKm = distance });
        Console.WriteLine($"Route {origin} -> {destination} added");
    }

    private void CreateBooking()
    {
        var passenger = PickPassenger();
        var route = PickRoute();
        var aircraft = PickAircraft();
        Console.Write("Seat: ");
        var seat = Console.ReadLine() ?? "";
        Console.Write("Price: ");
        var price = decimal.Parse(Console.ReadLine() ?? "0");
        var booking = _airline.CreateBooking(passenger, route, aircraft, seat, price);
        Console.WriteLine(booking.GetSummary());
    }

    private void ConfirmBooking()
    {
        var booking = PickBooking();
        booking.Confirm();
        Console.WriteLine(booking.GetSummary());
    }

    private void CancelBooking()
    {
        var booking = PickBooking();
        _airline.CancelBooking(booking.BookingId);
        Console.WriteLine($"Booking {booking.BookingId} cancelled.");
    }

    private void ProcessPayment()
    {
        var booking = PickBooking();
        var invoice = Invoice.Generate(booking);
        Console.Write("Available funds: ");
        var funds = decimal.Parse(Console.ReadLine() ?? "0");
        var payment = new Payment { InvoiceId = invoice.InvoiceId, PassengerId = booking.PassengerId, Amount = invoice.Amount };
        payment.Process(funds);
        Console.WriteLine(payment.GetReceipt());
    }

    private void CheckInBaggage()
    {
        Console.Write("Baggage tag: ");
        var tag = Console.ReadLine() ?? "";
        Console.Write("Weight kg: ");
        var weight = double.Parse(Console.ReadLine() ?? "0");
        var baggage = new Baggage { TagId = tag, WeightKg = weight, Destination = "Minsk" };
        baggage.CheckIn("FL-001");
        Console.WriteLine(baggage.GetTrackingInfo());
    }

    private void ParkAircraft()
    {
        var hangar = new Hangar { HangarId = "H-1", Capacity = 3 };
        var aircraft = PickAircraft();
        Console.WriteLine(hangar.ParkAircraft(aircraft) ? $"Parked in {hangar.HangarId}" : "Already parked");
    }

    private void PerformMaintenance()
    {
        var aircraft = PickAircraft();
        var technician = new Technician { Id = 2, FullName = "Anna Petrova", BaseSalary = 2500, Specialization = "Engines", CertificationLevel = "B2" };
        var record = technician.PerformRepair(aircraft, "Routine check", 500);
        record.Complete();
        Console.WriteLine(record.GetSummary());
    }

    private void AddFeedback()
    {
        Console.Write("Rating 1-5: ");
        var rating = int.Parse(Console.ReadLine() ?? "0");
        Console.Write("Comment: ");
        var comment = Console.ReadLine() ?? "";
        _service.CollectFeedback(new CustomerFeedback(rating, comment));
        Console.WriteLine(_service.GenerateServiceReport());
    }

    private void RecordFlight()
    {
        var aircraft = PickAircraft();
        Console.Write("Passengers on board: ");
        var onBoard = int.Parse(Console.ReadLine() ?? "0");
        _metrics.RecordFlight(onBoard, aircraft.Capacity);
        Console.WriteLine(_metrics.Refresh());
    }

    private void FinanceReport()
    {
        Console.Write("Revenue: ");
        var revenue = decimal.Parse(Console.ReadLine() ?? "0");
        Console.Write("Expenses: ");
        var expenses = decimal.Parse(Console.ReadLine() ?? "0");
        var analyzer = new ProfitAnalyzer { Revenue = revenue, Expenses = expenses, Period = "Current" };
        Console.WriteLine(analyzer.GetReport());
        Console.WriteLine(new TaxCalculator { Country = "BY" }.GetRates());
    }

    private Passenger PickPassenger()
    {
        if (_passengers.Count == 0) throw new InvalidPassengerDataException("No passengers registered yet.");
        for (var i = 0; i < _passengers.Count; i++) Console.WriteLine($"{i + 1}. {_passengers[i].FullName}");
        var index = int.Parse(Console.ReadLine() ?? "1") - 1;
        return _passengers[index];
    }

    private FlightRoute PickRoute()
    {
        if (_routes.Count == 0) throw new InvalidBookingDataException("No routes defined yet.");
        for (var i = 0; i < _routes.Count; i++) Console.WriteLine($"{i + 1}. {_routes[i].GetDescription()}");
        var index = int.Parse(Console.ReadLine() ?? "1") - 1;
        return _routes[index];
    }

    private Aircraft PickAircraft()
    {
        if (_airline.Fleet.Count == 0) throw new AircraftNotAvailableException("The fleet is empty.");
        for (var i = 0; i < _airline.Fleet.Count; i++) Console.WriteLine($"{i + 1}. {_airline.Fleet[i].RegistrationNumber}");
        var index = int.Parse(Console.ReadLine() ?? "1") - 1;
        return _airline.Fleet[index];
    }

    private Booking PickBooking()
    {
        if (_airline.Bookings.Count == 0) throw new BookingNotFoundException("No bookings exist yet.");
        for (var i = 0; i < _airline.Bookings.Count; i++) Console.WriteLine($"{i + 1}. {_airline.Bookings[i].GetSummary()}");
        var index = int.Parse(Console.ReadLine() ?? "1") - 1;
        return _airline.Bookings[index];
    }
}
