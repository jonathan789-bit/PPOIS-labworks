namespace AirlineLab;

public class PerformanceMetric
{
    public string Name { get; set; } = "";
    public double Value { get; set; }
    public double Target { get; set; }
    public string Unit { get; set; } = "";

    public bool IsMet() => Value >= Target;

    public int CompareToTarget() => Value.CompareTo(Target);

    public string GetReport() => $"{Name}: {Value:F1} {Unit} (target {Target:F1}, {(IsMet() ? "met" : "missed")})";
}

public class FuelConsumption
{
    public string AircraftId { get; set; } = "";
    public double LitersPerHour { get; set; }
    public double FlightHours { get; set; }
    public string Period { get; set; } = "";

    public double Average() => FlightHours == 0 ? 0 : LitersPerHour / FlightHours;

    public double Project(double plannedHours) => LitersPerHour * plannedHours;

    public string GetReport() => $"{AircraftId}: {LitersPerHour} L/h over {FlightHours} h ({Period})";
}

public class AirTrafficInfo
{
    public string Region { get; set; } = "";
    public string CongestionLevel { get; set; } = "Low";
    public string WeatherCondition { get; set; } = "Clear";

    public bool IsDelayLikely() => CongestionLevel is "High" or "Severe" || WeatherCondition is "Storm" or "Fog";

    public void Update(string congestion, string weather) { CongestionLevel = congestion; WeatherCondition = weather; }

    public string GetSummary() => $"{Region}: {CongestionLevel} congestion, {WeatherCondition}";
}

public class Metrics
{
    public List<PerformanceMetric> PerformanceMetrics { get; } = new();
    public List<FuelConsumption> FuelReports { get; } = new();
    public List<AirTrafficInfo> TrafficReports { get; } = new();
    public int FlightsCompleted { get; set; }
    public int Cancellations { get; set; }
    public int Delays { get; set; }
    public double OnTimePercent { get; set; }
    public double LoadFactor { get; set; }
    public decimal RevenueTotal { get; set; }
    public DateTime LastRefresh { get; set; } = DateTime.UtcNow;

    public void RecordFlight(int passengers, int capacity)
    {
        FlightsCompleted++;
        RevenueTotal += passengers * 120m;
        LoadFactor = capacity == 0 ? LoadFactor : (LoadFactor + (double)passengers / capacity) / 2;
        LastRefresh = DateTime.UtcNow;
    }

    public void RecordDelay() { Delays++; RecalculateOnTime(); }

    public void RecordCancellation() { Cancellations++; RecalculateOnTime(); }

    public void AddPerformanceMetric(PerformanceMetric metric) => PerformanceMetrics.Add(metric);

    public void AddFuelReport(FuelConsumption report) => FuelReports.Add(report);

    public void AddTrafficReport(AirTrafficInfo report) => TrafficReports.Add(report);

    public double ComputeOnTime()
    {
        var total = FlightsCompleted + Delays + Cancellations;
        OnTimePercent = total == 0 ? 0 : 100.0 * FlightsCompleted / total;
        return OnTimePercent;
    }

    public double ComputeLoadFactor() => LoadFactor;

    public string Refresh() { ComputeOnTime(); LastRefresh = DateTime.UtcNow; return $"Metrics refreshed: {OnTimePercent:F1}% on time"; }

    private void RecalculateOnTime() => ComputeOnTime();
}

public class ExpenseTracker
{
    public List<(string Category, decimal Amount)> Expenses { get; } = new();
    public decimal Total { get; set; }

    public void AddExpense(string category, decimal amount) { Expenses.Add((category, amount)); Total += amount; }

    public bool RemoveExpense(string category, decimal amount)
    {
        if (Expenses.Remove((category, amount))) { Total -= amount; return true; }
        return false;
    }

    public decimal GetTotal() => Total;

    public string GetBreakdown() => string.Join(", ", Expenses.GroupBy(e => e.Category).Select(g => $"{g.Key}: {g.Sum(e => e.Amount):N2}"));
}

public class ProfitAnalyzer
{
    public decimal Revenue { get; set; }
    public decimal Expenses { get; set; }
    public double TaxRate { get; set; } = 0.20;
    public string Period { get; set; } = "";

    public decimal GrossProfit() => Revenue - Expenses;

    public decimal NetProfit() => Math.Round(GrossProfit() * (decimal)(1 - TaxRate), 2);

    public double Margin() => Revenue == 0 ? 0 : (double)GrossProfit() / (double)Revenue * 100;

    public decimal Forecast(decimal growthPercent) => NetProfit() * (1 + growthPercent / 100);

    public string ComparePeriods(ProfitAnalyzer other) => $"This {Period}: {NetProfit():N2} vs {other.Period}: {other.NetProfit():N2}";

    public string GetReport() => $"Profit ({Period}): gross {GrossProfit():N2}, net {NetProfit():N2}, margin {Margin():F1}%";

    public bool IsProfitable() => NetProfit() > 0;
}

public class TaxCalculator
{
    public double Rate { get; set; } = 0.20;
    public string Country { get; set; } = "";

    public decimal CalculateVat(decimal amount) => Math.Round(amount * (decimal)Rate, 2);

    public decimal CalculateIncomeTax(decimal profit) => Math.Round(profit * (decimal)Rate, 2);

    public decimal CalculatePayrollTax(decimal payroll) => Math.Round(payroll * (decimal)(Rate / 2), 2);

    public string GetRates() => $"Tax rates in {Country}: {Rate:P0}";
}
