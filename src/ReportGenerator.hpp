#pragma once

#include <string>
#include <vector>

struct ReportRow {
    std::string instance;   // basename e.g. lavras02
    std::string name;      // from .dat Name
    double optimal;        // -1 if unknown
    double cost;
    std::string status;    // e.g. "OK", "FAIL"
    std::string route_details;  // e.g. "3 routes, 15 steps"
};

// Write consolidated table to results/report.html; optionally try to produce results/report.pdf via wkhtmltopdf.
void writeReport(const std::string& resultsDir, const std::vector<ReportRow>& rows);
