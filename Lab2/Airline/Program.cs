using AirlineLab;

var airline = new Airline { CompanyId = "AL-001", Name = "SkyLine Airways" };

// Fleet
var jet = new Airliner { RegistrationNumber = "EW-111AA", Model = "B737-800", Capacity = 180, SeatCount = 180, MaxTakeoffWeightTons = 79 };
jet.Refuel(80);
var regional = new RegionalJet { RegistrationNumber = "EW-222BB", Model = "CRJ-700", SeatCount = 70, RangeKm = 2500 };
regional.Refuel(50);
var freighter = new CargoPlane { RegistrationNumber = "EW-333CC", Model = "B747F", MaxPayloadTons = 100 };
airline.AddAircraft(jet);
airline.AddAircraft(regional);
airline.AddAircraft(freighter);

// Staff
var pilot = new Pilot { Id = 1, FullName = "Ivan Ivanov", BaseSalary = 4000, LicenseNumber = "PL-777", LicenseExpiry = DateTime.UtcNow.AddYears(2), TotalFlightHours = 3500 };
var technician = new Technician { Id = 2, FullName = "Anna Petrova", BaseSalary = 2500, Specialization = "Engines", CertificationLevel = "B2" };
airline.Crew.Add(pilot);
airline.Crew.Add(technician);

// Route and booking
var route = new FlightRoute { Origin = "Minsk", Destination = "Warsaw", DistanceKm = 480 };
var passenger = airline.RegisterPassenger("Jotso Pubgm", "MP1234567", "jotso@example.com", "+375290000000");
var booking = airline.CreateBooking(passenger, route, jet, "12A", 150);
booking.Confirm();
var invoice = Invoice.Generate(booking);
var payment = new Payment { InvoiceId = invoice.InvoiceId, PassengerId = passenger.Id, Amount = invoice.Amount };
payment.Process(200);
invoice.MarkPaid();

// Maintenance and tracking
var record = technician.PerformRepair(jet, "Engine filter replacement", 900);
record.Complete();
var tracking = new FlightTrackingSystem();
tracking.StartTracking(jet);

// Service
var service = new ServiceManagement();
service.CollectFeedback(passenger.AddFeedback(5, "Smooth flight, great crew!"));
var loyalty = new LoyaltyProgram();
loyalty.EarnPoints(1500);

// Metrics and finance
var metrics = new Metrics();
metrics.RecordFlight(160, jet.Capacity);
var analyzer = new ProfitAnalyzer { Revenue = 50000, Expenses = 32000, Period = "Q4 2026" };

Console.WriteLine("=== SkyLine Airways demo ===");
Console.WriteLine(airline.GetFleetReport());
Console.WriteLine(booking.GetSummary());
Console.WriteLine(payment.GetReceipt());
Console.WriteLine(record.GetSummary());
Console.WriteLine(tracking.MonitorAll());
Console.WriteLine(service.GenerateServiceReport());
Console.WriteLine($"Loyalty: {loyalty.PointsBalance} pts, tier {loyalty.Tier}");
Console.WriteLine(metrics.Refresh());
Console.WriteLine(analyzer.GetReport());

// Demonstrate exceptions
try
{
    airline.CreateBooking(passenger, route, freighter, "01C", 300); // cargo plane is refueled at 0%
}
catch (AircraftNotAvailableException ex)
{
    Console.WriteLine($"Expected error: {ex.Message}");
}

try
{
    var heavy = new Baggage { TagId = "BAG-001", WeightKg = 45 };
    heavy.CheckIn("FL-001");
}
catch (BaggageOverweightException ex)
{
    Console.WriteLine($"Expected error: {ex.Message}");
}
