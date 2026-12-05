namespace AirlineLab;

public class CustomerFeedback
{
    public int Rating { get; set; }
    public string Comment { get; set; } = "";

    public CustomerFeedback(int rating, string comment) { Rating = rating; Comment = comment; }

    public bool Validate() => Rating is >= 1 and <= 5;

    public string Categorize() => Rating switch
    {
        >= 4 => "Positive",
        3 => "Neutral",
        _ => "Negative"
    };

    public void Publish() { /* makes the feedback visible to service staff */ }

    public string GetSummary() => $"[{Rating}/5, {Categorize()}] {Comment}";
}

public class ServiceQualityMonitor
{
    public double MinAcceptableRating { get; set; } = 3.5;
    public double CurrentRating { get; set; }
    public List<string> Alerts { get; } = new();

    public void Monitor(IReadOnlyList<CustomerFeedback> feedback)
    {
        CurrentRating = feedback.Count == 0 ? 0 : feedback.Average(f => f.Rating);
        if (CurrentRating < MinAcceptableRating) RaiseAlert($"Average rating {CurrentRating:F1} below {MinAcceptableRating}");
    }

    public void RaiseAlert(string alert) => Alerts.Add(alert);

    public string GetReport() => $"Quality: {CurrentRating:F1}/5 (min {MinAcceptableRating}), {Alerts.Count} alerts";

    public void Reset() { Alerts.Clear(); CurrentRating = 0; }
}

public class LoyaltyProgram
{
    public int PointsBalance { get; set; }
    public string Tier { get; set; } = "Basic";

    public void EarnPoints(int points) { PointsBalance += points; UpdateTier(); }

    public bool RedeemPoints(int points)
    {
        if (PointsBalance < points) throw new InsufficientFundsException($"Only {PointsBalance} loyalty points available.");
        PointsBalance -= points;
        return true;
    }

    private void UpdateTier() => Tier = PointsBalance switch
    {
        >= 10000 => "Platinum",
        >= 5000 => "Gold",
        >= 1000 => "Silver",
        _ => "Basic"
    };
}

public class ServiceManagement
{
    public List<CustomerFeedback> Feedback { get; } = new();
    public ServiceQualityMonitor QualityMonitor { get; } = new();
    public LoyaltyProgram LoyaltyProgram { get; } = new();
    public int ComplaintCount { get; set; }
    public double AverageRating { get; set; }
    public double ResponseTimeHours { get; set; } = 24;
    public int StaffOnDuty { get; set; } = 5;

    private readonly List<string> _openCases = new();

    public void CollectFeedback(CustomerFeedback feedback)
    {
        if (!feedback.Validate()) throw new InvalidPassengerDataException("Rating must be between 1 and 5.");
        Feedback.Add(feedback);
    }

    public void ProcessComplaint(string complaint) { ComplaintCount++; _openCases.Add(complaint); }

    public string EscalateComplaint(string complaint) => $"Complaint escalated: {complaint}";

    public void PublishSurvey() { /* sends a satisfaction survey to recent passengers */ }

    public double RateService()
    {
        AverageRating = Feedback.Count == 0 ? 0 : Feedback.Average(f => f.Rating);
        return AverageRating;
    }

    public string RespondToFeedback(CustomerFeedback feedback) => $"Response to: {feedback.GetSummary()}";

    public string GenerateServiceReport() =>
        $"Service report: {Feedback.Count} feedback items, avg {RateService():F1}, {ComplaintCount} complaints";

    public void TrainStaff(string topic) { /* schedules staff training */ }

    public void NotifyPassengers(string message) { /* broadcasts a notification */ }

    public string CloseCase(string complaint)
    {
        _openCases.Remove(complaint);
        return $"Case closed: {complaint}";
    }
}
