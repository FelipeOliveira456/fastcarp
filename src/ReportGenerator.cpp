#include "ReportGenerator.hpp"
#include <fstream>
#include <sstream>
#include <cstdlib>

static std::string escapeHtml(const std::string& s) {
    std::string out;
    for (char c : s) {
        if (c == '&') out += "&amp;";
        else if (c == '<') out += "&lt;";
        else if (c == '>') out += "&gt;";
        else if (c == '"') out += "&quot;";
        else out += c;
    }
    return out;
}

static std::string gapStr(double optimal, double cost) {
    if (optimal < 0) return "—";
    if (optimal <= 0) return "—";
    double gap = cost - optimal;
    double pct = (gap / optimal) * 100.0;
    std::ostringstream o;
    o.precision(2);
    o << std::fixed << gap << " (" << pct << "%)";
    return o.str();
}

void writeReport(const std::string& resultsDir, const std::vector<ReportRow>& rows) {
    std::string htmlPath = resultsDir + "/report.html";
    std::ofstream out(htmlPath);
    if (!out) return;

    out << "<!DOCTYPE html><html><head><meta charset=\"UTF-8\"><title>FastCARP Report</title>\n";
    out << "<style>table{border-collapse:collapse}th,td{border:1px solid #333;padding:6px}th{background:#ddd}</style></head><body>\n";
    if (rows.empty()) {
        out << "<p>Sem dados para consolidar.</p>\n";
    } else {
        out << "<table>\n<tr><th>Instância</th><th>Nome</th><th>Valor ótimo</th><th>Custo obtido</th><th>Gap</th><th>Status</th><th>Detalhes rota</th></tr>\n";
        for (const auto& r : rows) {
            out << "<tr><td>" << escapeHtml(r.instance) << "</td><td>" << escapeHtml(r.name) << "</td><td>";
            if (r.optimal < 0) out << "—"; else out << r.optimal;
            out << "</td><td>" << r.cost << "</td><td>" << escapeHtml(gapStr(r.optimal, r.cost))
                << "</td><td>" << escapeHtml(r.status) << "</td><td>" << escapeHtml(r.route_details) << "</td></tr>\n";
        }
        out << "</table>\n";
    }
    out << "</body></html>\n";

    std::string pdfPath = resultsDir + "/report.pdf";
    int ret = std::system(("wkhtmltopdf -q \"" + htmlPath + "\" \"" + pdfPath + "\" 2>/dev/null").c_str());
    if (ret != 0)
        ret = std::system(("weasyprint \"" + htmlPath + "\" \"" + pdfPath + "\" 2>/dev/null").c_str());
    (void)ret;
}
