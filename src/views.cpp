/*
 * views.cpp - SFML drawing for the four screens.
 *
 * CS 201 Project #3/#4 - Nota Hospital Simulation
 * Screens 3 and 4 (shift timeline, statistics dashboard) are Addition 4.
 */
#include "views.h"

#include <algorithm>
#include <fstream>
#include <iomanip>
#include <sstream>

// Window layout constants.
static const float kWinW = 1280.f;
static const float kHeaderH = 64.f;

// Palette.
static const sf::Color kPanel(28, 31, 40);
static const sf::Color kPanelAlt(35, 39, 50);
static const sf::Color kInk(228, 232, 240);
static const sf::Color kMuted(140, 148, 165);
static const sf::Color kAccent(94, 162, 255);
static const sf::Color kGood(86, 190, 125);
static const sf::Color kWarn(226, 173, 74);
static const sf::Color kBad(224, 92, 92);

bool Renderer::load()
{
    // Try a bundled font first, then the usual system fonts on macOS and
    // Linux, so the project runs on a grader's machine without changes.
    const char *candidates[] = {
        "assets/font.ttf",
        "/System/Library/Fonts/Supplemental/Arial.ttf",
        "/System/Library/Fonts/Helvetica.ttc",
        "/Library/Fonts/Arial.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        "/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf",
        "/usr/share/fonts/TTF/DejaVuSans.ttf"
    };
    for (const char *path : candidates) {
        // Check the file is there first: asking SFML to open a missing
        // font makes it print its own error, which is just noise here.
        std::ifstream probe(path);
        if (!probe.good())
            continue;
        probe.close();
        if (font_.openFromFile(path))
            return true;
    }
    return false;
}

void Renderer::text(sf::RenderWindow &w, const std::string &s, float x, float y,
                    unsigned size, sf::Color color)
{
    sf::Text t(font_, s, size);
    t.setPosition({x, y});
    t.setFillColor(color);
    w.draw(t);
}

void Renderer::box(sf::RenderWindow &w, float x, float y, float width, float height,
                   sf::Color fill, sf::Color outline)
{
    sf::RectangleShape r({width, height});
    r.setPosition({x, y});
    r.setFillColor(fill);
    if (outline != sf::Color::Transparent) {
        r.setOutlineColor(outline);
        r.setOutlineThickness(1.f);
    }
    w.draw(r);
}

sf::Color conditionColor(int condition)
{
    if (condition >= 9) return kBad;
    if (condition >= 7) return sf::Color(230, 130, 80);
    if (condition >= 4) return kWarn;
    return kGood;
}

// Formats a tick as HH:MM.
static std::string hhmm(int tick)
{
    int m = ((tick % 1440) + 1440) % 1440;
    std::ostringstream os;
    os << std::setfill('0') << std::setw(2) << m / 60 << ":" << std::setw(2) << m % 60;
    return os.str();
}

/* ------------------------------------------------------------------
 * Shared chrome
 * ------------------------------------------------------------------ */

void drawChrome(sf::RenderWindow &w, Renderer &r, const Hospital &h, Screen screen)
{
    r.box(w, 0, 0, kWinW, kHeaderH, kPanel);
    r.text(w, "Nota Hospital", 20, 12, 22, kInk);
    r.text(w, h.clockString(), 20, 38, 15, kAccent);

    // Tab strip: the active screen is highlighted.
    const char *names[] = {"Hospital", "Lookup", "Timeline", "Stats"};
    Screen order[] = {Screen::Hospital, Screen::Lookup, Screen::Timeline, Screen::Stats};
    float x = 210.f;
    for (int i = 0; i < 4; i++) {
        bool active = (order[i] == screen);
        r.box(w, x, 16, 104, 32, active ? kAccent : kPanelAlt);
        r.text(w, names[i], x + 16, 23, 15, active ? sf::Color(12, 16, 24) : kMuted);
        x += 112.f;
    }

    std::ostringstream hint;
    hint << "Tab: switch view    Right: +1 min    Up: skip to next event    Down: +1 hour    Esc: quit";
    r.text(w, hint.str(), 680, 14, 13, kMuted);
    std::ostringstream counts;
    counts << "active records " << h.activePatientCount()
           << "    queued events " << h.queuedEvents();
    r.text(w, counts.str(), 680, 36, 13, kMuted);
}

/* ------------------------------------------------------------------
 * Screen 1: waiting room and treatment (Project 3 visual component)
 * ------------------------------------------------------------------ */

void drawHospitalView(sf::RenderWindow &w, Renderer &r, const Hospital &h)
{
    const float top = kHeaderH + 16.f;

    // --- waiting room, in priority order from the triage queue ---
    r.box(w, 16, top, 620, 620, kPanel);
    r.text(w, "Waiting room", 32, top + 12, 18, kInk);
    r.text(w, "ordered by the indexed priority queue: condition, then arrival",
           32, top + 36, 12, kMuted);

    std::vector<Patient *> queue = h.triage().snapshot();
    float y = top + 64.f;
    int shown = 0;
    for (Patient *p : queue) {
        if (shown >= 18) {
            r.text(w, "... and " + std::to_string((int)queue.size() - shown) + " more",
                   32, y + 4, 13, kMuted);
            break;
        }
        r.box(w, 32, y, 588, 26, (shown % 2) ? kPanelAlt : kPanel);
        r.text(w, std::to_string(shown + 1) + ".", 40, y + 5, 14, kMuted);
        r.text(w, p->name(), 72, y + 5, 14, kInk);
        r.text(w, "age " + std::to_string(p->age()), 300, y + 5, 13, kMuted);
        // Condition chip, coloured by severity.
        r.box(w, 380, y + 4, 34, 18, conditionColor(p->condition()));
        r.text(w, std::to_string(p->condition()), 391, y + 4, 13, sf::Color(14, 16, 22));
        r.text(w, "waiting " + std::to_string(h.tick() - p->arrivalTick()) + " min",
               430, y + 5, 13, kMuted);
        y += 28.f;
        shown++;
    }
    if (queue.empty())
        r.text(w, "No patients waiting.", 32, top + 70, 14, kMuted);

    // --- patients currently with a doctor ---
    r.box(w, 652, top, 612, 300, kPanel);
    r.text(w, "In treatment", 668, top + 12, 18, kInk);
    std::vector<const Patient *> seen = h.inTreatment();
    y = top + 44.f;
    for (const Patient *p : seen) {
        if (y > top + 270) break;
        r.box(w, 668, y, 580, 26, kPanelAlt);
        r.text(w, p->name(), 676, y + 5, 14, kInk);
        r.box(w, 900, y + 4, 34, 18, conditionColor(p->condition()));
        r.text(w, std::to_string(p->condition()), 911, y + 4, 13, sf::Color(14, 16, 22));
        r.text(w, "Dr. " + p->doctorName(), 950, y + 5, 13, kAccent);
        y += 28.f;
    }
    if (seen.empty())
        r.text(w, "No patients being seen.", 668, top + 48, 14, kMuted);

    // --- doctors on shift right now ---
    r.box(w, 652, top + 316, 612, 304, kPanel);
    r.text(w, "Doctors on shift", 668, top + 328, 18, kInk);
    y = top + 360.f;
    int onShift = 0;
    for (const Doctor *d : h.doctors()) {
        if (!d->onShiftAt(h.tick()))
            continue;
        if (y > top + 590) break;
        r.box(w, 668, y, 580, 26, kPanelAlt);
        r.text(w, "Dr. " + d->name(), 676, y + 5, 14, kInk);
        r.text(w, "skill " + std::to_string(d->skill()), 900, y + 5, 13, kMuted);
        r.text(w, d->busy() ? "with a patient" : "free", 990, y + 5, 13,
               d->busy() ? kWarn : kGood);
        r.text(w, hhmm(d->shiftStart()) + "-" + hhmm(d->shiftEnd()), 1120, y + 5, 13, kMuted);
        y += 28.f;
        onShift++;
    }
    if (onShift == 0)
        r.text(w, "Nobody is on shift.", 668, top + 364, 14, kBad);
}

/* ------------------------------------------------------------------
 * Screen 2: lookup (Project 3 visual component)
 * ------------------------------------------------------------------ */

void drawLookupView(sf::RenderWindow &w, Renderer &r, const Hospital &h,
                    const std::string &query)
{
    const float top = kHeaderH + 16.f;
    r.box(w, 16, top, 1248, 56, kPanel);
    r.text(w, "Type a name to search the B-Trees (Backspace to edit):", 32, top + 8, 13, kMuted);
    r.text(w, query.empty() ? "_" : query + "_", 32, top + 28, 18, kAccent);

    // --- patient matches ---
    r.box(w, 16, top + 72, 616, 548, kPanel);
    r.text(w, "Active patients", 32, top + 84, 18, kInk);
    std::vector<const Patient *> patients = h.findPatients(query);
    float y = top + 116.f;
    for (const Patient *p : patients) {
        r.box(w, 32, y, 584, 46, kPanelAlt);
        r.text(w, p->name(), 40, y + 5, 15, kInk);
        r.text(w, "age " + std::to_string(p->age()) + "   dob " + p->dob(),
               40, y + 26, 12, kMuted);
        r.box(w, 430, y + 12, 34, 20, conditionColor(p->condition()));
        r.text(w, std::to_string(p->condition()), 441, y + 13, 13, sf::Color(14, 16, 22));
        const char *state = p->status() == PatientStatus::Waiting ? "waiting"
                          : p->status() == PatientStatus::BeingSeen ? "being seen"
                          : "discharged";
        r.text(w, state, 480, y + 15, 13, kMuted);
        y += 50.f;
    }
    if (query.empty())
        r.text(w, "Start typing a patient's name.", 32, top + 120, 14, kMuted);
    else if (patients.empty())
        r.text(w, "No active patient matches that name.", 32, top + 120, 14, kMuted);

    // --- doctor matches ---
    r.box(w, 648, top + 72, 616, 548, kPanel);
    r.text(w, "Doctors", 664, top + 84, 18, kInk);
    std::vector<const Doctor *> docs = h.findDoctors(query);
    y = top + 116.f;
    for (const Doctor *d : docs) {
        r.box(w, 664, y, 584, 46, kPanelAlt);
        r.text(w, "Dr. " + d->name(), 672, y + 5, 15, kInk);
        r.text(w, "age " + std::to_string(d->age()) + "   dob " + d->dob(),
               672, y + 26, 12, kMuted);
        r.text(w, "skill " + std::to_string(d->skill()), 1020, y + 8, 13, kMuted);
        r.text(w, hhmm(d->shiftStart()) + " - " + hhmm(d->shiftEnd()), 1020, y + 26, 13, kMuted);
        r.text(w, d->onShiftAt(h.tick()) ? "on shift" : "off shift", 900, y + 16, 13,
               d->onShiftAt(h.tick()) ? kGood : kMuted);
        y += 50.f;
    }
    if (!query.empty() && docs.empty())
        r.text(w, "No doctor matches that name.", 664, top + 120, 14, kMuted);
}

/* ------------------------------------------------------------------
 * Screen 3: shift timeline (Addition 4)
 * ------------------------------------------------------------------ */

void drawTimelineView(sf::RenderWindow &w, Renderer &r, const Hospital &h)
{
    const float top = kHeaderH + 16.f;
    r.box(w, 16, top, 1248, 604, kPanel);
    r.text(w, "Shift timeline", 32, top + 12, 18, kInk);
    r.text(w, "one row per doctor across a 24-hour day; the line marks the current time",
           32, top + 36, 12, kMuted);

    const float gridX = 190.f;             // where the bars start
    const float gridW = 960.f;             // width of a full day
    const float rowH = 54.f;
    const float gridTop = top + 86.f;

    // Hour grid and labels.
    for (int hour = 0; hour <= 24; hour += 2) {
        float x = gridX + gridW * (hour / 24.f);
        r.box(w, x, gridTop - 18, 1.f, 18 + rowH * 7 + 8, sf::Color(52, 57, 70));
        r.text(w, (hour < 10 ? "0" : "") + std::to_string(hour) + ":00", x - 14,
               gridTop - 34, 11, kMuted);
    }

    float y = gridTop;
    for (const Doctor *d : h.doctors()) {
        r.text(w, "Dr. " + d->name(), 32, y + 10, 14, kInk);
        r.text(w, "skill " + std::to_string(d->skill()), 32, y + 30, 11, kMuted);
        r.box(w, gridX, y, gridW, rowH - 10, sf::Color(24, 27, 35));   // off-shift track

        // A shift that wraps past midnight is drawn as two bars.
        int s = d->shiftStart(), e = d->shiftEnd();
        struct Span { int from, to; };
        std::vector<Span> spans;
        if (s <= e)
            spans.push_back({s, e});
        else {
            spans.push_back({s, 1440});
            spans.push_back({0, e});
        }

        bool busyNow = d->busy();
        for (const Span &sp : spans) {
            float x0 = gridX + gridW * (sp.from / 1440.f);
            float x1 = gridX + gridW * (sp.to / 1440.f);
            // Shade by what the doctor is doing at the current tick.
            bool coversNow = d->onShiftAt(h.tick());
            sf::Color fill = coversNow ? (busyNow ? kWarn : kGood) : sf::Color(62, 86, 112);
            r.box(w, x0, y, x1 - x0, rowH - 10, fill);
            if (coversNow && busyNow)
                r.text(w, d->currentPatient().name, x0 + 8, y + 12, 12,
                       sf::Color(20, 22, 28));
        }
        r.text(w, hhmm(s) + " - " + hhmm(e), gridX + gridW + 8, y + 12, 11, kMuted);
        y += rowH;
    }

    // Current-time marker.
    float nowX = gridX + gridW * ((h.tick() % 1440) / 1440.f);
    r.box(w, nowX, gridTop - 20, 2.f, rowH * 7 + 16, kAccent);
    r.text(w, hhmm(h.tick()), nowX - 16, gridTop - 56, 13, kAccent);   // above the hour labels

    // Legend.
    float ly = gridTop + rowH * 7 + 26;
    struct Key { const char *label; sf::Color c; };
    Key keys[] = {{"off shift", sf::Color(62, 86, 112)},
                  {"on shift, free", kGood},
                  {"on shift, with a patient", kWarn}};
    float lx = 32.f;
    for (const Key &k : keys) {
        r.box(w, lx, ly, 16, 14, k.c);
        r.text(w, k.label, lx + 24, ly - 2, 13, kMuted);
        lx += 24 + 10 + 9.5f * (float)std::string(k.label).size() + 24;
    }
}

/* ------------------------------------------------------------------
 * Screen 4: statistics dashboard (Addition 4)
 * ------------------------------------------------------------------ */

void drawStatsView(sf::RenderWindow &w, Renderer &r, const Hospital &h)
{
    const float top = kHeaderH + 16.f;
    const Stats &s = h.stats();

    // --- counter tiles ---
    struct Tile { const char *label; int value; sf::Color c; float width; };
    Tile tiles[] = {{"Waiting", s.waiting, kAccent, 258.f},
                    {"Being seen", s.beingSeen, kWarn, 258.f},
                    {"Discharged", s.discharged, kGood, 258.f},
                    {"Became critical while waiting", s.becameCritical, kBad, 446.f}};
    float x = 16.f;
    for (const Tile &t : tiles) {
        float width = t.width;
        r.box(w, x, top, width, 92, kPanel);
        r.text(w, t.label, x + 16, top + 14, 13, kMuted);
        r.text(w, std::to_string(t.value), x + 16, top + 36, 38, t.c);
        x += width + 14.f;
    }

    // --- average wait by arrival condition ---
    r.box(w, 16, top + 106, 740, 320, kPanel);
    r.text(w, "Average wait by arrival condition", 32, top + 118, 18, kInk);
    r.text(w, "minutes from arrival until a doctor started treatment",
           32, top + 142, 12, kMuted);

    double worst = 1.0;
    for (int c = 0; c <= 10; c++)
        worst = std::max(worst, s.averageWait(c));

    const float chartTop = top + 170.f;
    const float chartH = 210.f;
    const float barW = 54.f;
    for (int c = 0; c <= 10; c++) {
        double avg = s.averageWait(c);
        float barH = (float)(chartH * (avg / worst));
        float bx = 40.f + c * (barW + 10.f);
        r.box(w, bx, chartTop + chartH - barH, barW, barH, conditionColor(c));
        r.text(w, std::to_string(c), bx + 20, chartTop + chartH + 6, 13, kMuted);
        if (s.waitCount[c] > 0) {
            std::ostringstream os;
            os << (int)(avg + 0.5);
            r.text(w, os.str(), bx + 14, chartTop + chartH - barH - 18, 12, kInk);
        }
    }
    r.text(w, "condition level on arrival", 300, chartTop + chartH + 26, 12, kMuted);

    // --- event log ---
    r.box(w, 772, top + 106, 492, 514, kPanel);
    r.text(w, "Event log (last 20)", 788, top + 118, 18, kInk);
    float y = top + 150.f;
    for (const std::string &line : h.log()) {
        r.text(w, line, 788, y, 12, kMuted);
        y += 18.f;
    }
    if (h.log().empty())
        r.text(w, "Nothing has happened yet.", 788, y, 13, kMuted);

    // --- throughput summary ---
    r.box(w, 16, top + 440, 740, 180, kPanel);
    r.text(w, "Throughput", 32, top + 452, 18, kInk);
    int totalSeen = 0;
    long totalWait = 0;
    for (int c = 0; c <= 10; c++) {
        totalSeen += s.waitCount[c];
        totalWait += s.waitSum[c];
    }
    std::ostringstream line1, line2, line3;
    line1 << "Patients started treatment: " << totalSeen;
    line2 << "Mean wait across all patients: "
          << (totalSeen ? (int)(totalWait / totalSeen) : 0) << " min";
    line3 << "Active records held in the B-Tree: " << h.activePatientCount()
          << "   (discharged patients are deleted from it)";
    r.text(w, line1.str(), 32, top + 484, 14, kInk);
    r.text(w, line2.str(), 32, top + 510, 14, kInk);
    r.text(w, line3.str(), 32, top + 536, 14, kMuted);
    std::ostringstream line4;
    line4 << "Next queued event at " << (h.nextEventTick() < 0 ? "-" : hhmm(h.nextEventTick()));
    r.text(w, line4.str(), 32, top + 562, 14, kMuted);
}
