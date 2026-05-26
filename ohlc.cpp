// ohlc.cpp
// A small command-line tool that reads timestamped market data from a CSV file
// and computes OHLC (Open, High, Low, Close) values grouped by date.

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <map>
#include <iomanip>
#include <stdexcept>
#include <algorithm>

namespace ohlc {

// A single row of market data from the CSV.
struct PricePoint {
    std::string date;
    std::string time;
    double price;
};

// OHLC bar for a single date.
struct Bar {
    double open  = 0.0;
    double high  = 0.0;
    double low   = 0.0;
    double close = 0.0;
};

// Trim leading/trailing whitespace from a string in place.
// Cheap helper so messy CSV rows don't break std::stod.
static void trim(std::string& s) {
    auto notSpace = [](unsigned char c) { return !std::isspace(c); };
    s.erase(s.begin(), std::find_if(s.begin(), s.end(), notSpace));
    s.erase(std::find_if(s.rbegin(), s.rend(), notSpace).base(), s.end());
}

// Parse a single CSV line into a PricePoint.
// Returns false if the line is malformed so the caller can skip it.
static bool parseLine(const std::string& line, PricePoint& out) {
    std::stringstream ss(line);
    std::string priceStr;

    if (!std::getline(ss, out.date, ','))  return false;
    if (!std::getline(ss, out.time, ','))  return false;
    if (!std::getline(ss, priceStr, ','))  return false;

    trim(out.date);
    trim(out.time);
    trim(priceStr);

    if (out.date.empty() || priceStr.empty()) return false;

    try {
        out.price = std::stod(priceStr);
    } catch (const std::exception&) {
        return false;
    }
    return true;
}

// Reads the CSV file at `filename` and returns a vector of PricePoints.
// Expects a header row: date,time,price
// Malformed rows are skipped with a warning to stderr.
std::vector<PricePoint> readCSV(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        throw std::runtime_error("could not open file: " + filename);
    }

    std::vector<PricePoint> points;
    std::string line;
    bool isHeader = true;
    std::size_t lineNum = 0;
    std::size_t skipped = 0;

    while (std::getline(file, line)) {
        ++lineNum;
        if (isHeader) { isHeader = false; continue; }
        if (line.empty()) continue;

        PricePoint p;
        if (parseLine(line, p)) {
            points.push_back(std::move(p));
        } else {
            ++skipped;
            std::cerr << "warning: skipping malformed line " << lineNum << "\n";
        }
    }

    if (skipped > 0) {
        std::cerr << "skipped " << skipped << " malformed lines total\n";
    }
    return points;
}

// Groups price points by date and computes the OHLC bar for each day.
// Open  = first price seen for the date
// High  = max price for the date
// Low   = min price for the date
// Close = last price seen for the date
//
// Uses std::map so output comes back sorted by date with no extra work.
std::map<std::string, Bar> computeOHLC(const std::vector<PricePoint>& points) {
    std::map<std::string, Bar> bars;

    for (const auto& p : points) {
        auto [it, inserted] = bars.try_emplace(p.date);
        Bar& bar = it->second;

        if (inserted) {
            bar.open = bar.high = bar.low = bar.close = p.price;
        } else {
            if (p.price > bar.high) bar.high = p.price;
            if (p.price < bar.low)  bar.low  = p.price;
            bar.close = p.price;
        }
    }
    return bars;
}

// Prints the OHLC results as a formatted table.
void printOHLC(const std::map<std::string, Bar>& bars, std::ostream& out = std::cout) {
    out << std::fixed << std::setprecision(2);
    out << std::left  << std::setw(14) << "Date"
        << std::right << std::setw(10) << "Open"
        << std::setw(10) << "High"
        << std::setw(10) << "Low"
        << std::setw(10) << "Close" << "\n";
    out << std::string(54, '-') << "\n";

    for (const auto& [date, bar] : bars) {
        out << std::left  << std::setw(14) << date
            << std::right << std::setw(10) << bar.open
            << std::setw(10) << bar.high
            << std::setw(10) << bar.low
            << std::setw(10) << bar.close << "\n";
    }
}

} // namespace ohlc

int main(int argc, char* argv[]) {
    const std::string filename = (argc > 1) ? argv[1] : "data.csv";

    try {
        std::cout << "Reading market data from: " << filename << "\n\n";

        const auto points = ohlc::readCSV(filename);
        if (points.empty()) {
            std::cerr << "no data loaded\n";
            return 1;
        }

        std::cout << "Loaded " << points.size() << " price points.\n\n";

        const auto bars = ohlc::computeOHLC(points);
        ohlc::printOHLC(bars);
    } catch (const std::exception& e) {
        std::cerr << "error: " << e.what() << "\n";
        return 1;
    }

    return 0;
}
