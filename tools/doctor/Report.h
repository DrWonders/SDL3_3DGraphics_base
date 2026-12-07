// Report.h
//
// What it does: the Report class collects the doctor's results, prints each
// line as it is added, and can save the whole report to a file.
//
// Why it exists: keeping the report in one object means the console output,
// the copyable block and the saved file always say exactly the same thing.
//
// When you might open it: only if you are curious how the doctor works.

#pragma once

#include <string>

class Report
{
public:
    // How a check turned out. INFO lines are facts, not checks.
    enum class Status
    {
        Info,
        Pass,
        Warn,
        Fail
    };

    // Adds one line such as "[PASS] GPU device   created".
    void AddLine(Status status, const std::string& check, const std::string& detail);

    // Adds extra lines of advice under the previous line.
    void AddNote(const std::string& note);

    int Failures() const { return m_failures; }
    int Warnings() const { return m_warnings; }

    // The full report, between BEGIN and END marker lines, ready to paste.
    std::string CopyableBlock() const;

    // Saves CopyableBlock to a file. Returns false, and logs why, on failure.
    bool SaveTo(const std::string& path) const;

private:
    const char* StatusName(Status status) const;

    std::string m_text;
    int m_failures = 0;
    int m_warnings = 0;
};
