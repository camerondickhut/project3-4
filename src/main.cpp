/*
 * main.cpp - Entry point for the Nota Hospital simulation.
 *
 * CS 201 Project #3/#4 - Nota Hospital Simulation
 *
 * Team:       Faizan Khan, Tsion Brook Shamsu, Cameron Dickhut, Joseph McKinstry
 * Instructor: Don Yessick
 * TA:         Lucas Hasting
 *
 * Loads the dataset, then opens an SFML window with four screens (Tab to
 * switch): the waiting room, a patient/doctor lookup, the shift timeline
 * and the statistics dashboard. Time only moves when the user asks it to,
 * as the assignment allows.
 *
 * Controls:
 *   Tab     next screen
 *   Right   advance one minute
 *   Down    advance one hour
 *   Up      skip straight to the next queued event
 *   Esc     quit
 *   letters type into the search box on the Lookup screen
 *
 * Usage:
 *   ./hospital                     run the simulation window
 *   ./hospital --headless 1440     run 1440 ticks with no window, print a summary
 *   ./hospital --data other/dir    read patients.csv and doctors.csv from there
 *
 * Sources:
 *   - Cormen, Leiserson, Rivest, Stein, "Introduction to Algorithms", 4th ed.
 *     (B-Tree insert, search and delete; heaps).
 *   - SFML 3 documentation, https://www.sfml-dev.org/documentation/3.0.0/
 */
#include <SFML/Graphics.hpp>

#include <iostream>
#include <optional>
#include <string>

#include "data_loader.h"
#include "hospital.h"
#include "views.h"

/*
 * runHeadless
 * Runs the simulation with no window and prints a summary. Used for
 * checking behaviour quickly and on machines with no display.
 * Input:  h - the loaded simulation; ticks - how many ticks to run.
 * Output: 0 on success.
 */
static int runHeadless(Hospital &h, int ticks)
{
    h.start();
    for (int i = 0; i < ticks; i++)
        h.stepTick();

    const Stats &s = h.stats();
    std::cout << "=== Nota Hospital, headless run of " << ticks << " ticks ===\n";
    std::cout << "clock                 " << h.clockString() << "\n";
    std::cout << "waiting               " << s.waiting << "\n";
    std::cout << "being seen            " << s.beingSeen << "\n";
    std::cout << "discharged            " << s.discharged << "\n";
    std::cout << "became critical       " << s.becameCritical << "\n";
    std::cout << "active B-Tree records " << h.activePatientCount() << "\n";
    std::cout << "events still queued   " << h.queuedEvents() << "\n";
    std::cout << "\naverage wait by arrival condition (minutes)\n";
    for (int c = 0; c <= 10; c++)
        if (s.waitCount[c] > 0)
            std::cout << "  level " << c << ": " << (int)(s.averageWait(c) + 0.5)
                      << "  (" << s.waitCount[c] << " patients)\n";
    return 0;
}

int main(int argc, char *argv[])
{
    std::string dataDir = "data";
    int headlessTicks = 0;
    std::string shotDir;      // --shots: save one PNG per screen, then exit
    int shotTicks = 600;

    // --- command line ---
    for (int i = 1; i < argc; i++) {
        std::string arg = argv[i];
        if (arg == "--headless" && i + 1 < argc)
            headlessTicks = std::stoi(argv[++i]);
        else if (arg == "--data" && i + 1 < argc)
            dataDir = argv[++i];
        else if (arg == "--shots" && i + 1 < argc)
            shotDir = argv[++i];
        else if (arg == "--shot-ticks" && i + 1 < argc)
            shotTicks = std::stoi(argv[++i]);
        else {
            std::cerr << "usage: " << argv[0]
                      << " [--headless TICKS] [--data DIR]"
                      << " [--shots DIR [--shot-ticks N]]\n";
            return 1;
        }
    }

    // --- load the dataset ---
    Hospital hospital;
    int doctors = loadDoctors(dataDir + "/doctors.csv", hospital);
    int patients = loadPatients(dataDir + "/patients.csv", hospital);
    if (doctors < 0 || patients < 0) {
        std::cerr << "error: could not read " << dataDir
                  << "/doctors.csv and " << dataDir << "/patients.csv\n"
                  << "run the program from the repository root, or pass --data DIR\n";
        return 1;
    }
    std::cout << "Loaded " << patients << " patients and " << doctors << " doctors from "
              << dataDir << "/\n";

    if (headlessTicks > 0)
        return runHeadless(hospital, headlessTicks);

    // --- window ---
    sf::RenderWindow window(sf::VideoMode({1280u, 760u}), "Nota Hospital Simulation");
    window.setFramerateLimit(60);

    Renderer renderer;
    if (!renderer.load()) {
        std::cerr << "error: no usable font found. Put a .ttf at assets/font.ttf\n";
        return 1;
    }

    hospital.start();
    Screen screen = Screen::Hospital;
    std::string query;

    // --shots: run forward, save a PNG of each screen, and exit. Used to
    // produce the screenshots in the report without clicking through.
    if (!shotDir.empty()) {
        for (int i = 0; i < shotTicks; i++)
            hospital.stepTick();
        const Screen all[] = {Screen::Hospital, Screen::Lookup, Screen::Timeline,
                              Screen::Stats};
        const char *names[] = {"hospital", "lookup", "timeline", "stats"};
        sf::Texture shot(window.getSize());
        for (int i = 0; i < 4; i++) {
            // Draw twice: the window is double buffered, so reading it
            // straight after the first display() would capture the
            // previous frame.
            for (int pass = 0; pass < 2; pass++) {
                window.clear(sf::Color(18, 20, 26));
                drawChrome(window, renderer, hospital, all[i]);
                switch (all[i]) {
                    case Screen::Hospital: drawHospitalView(window, renderer, hospital); break;
                    case Screen::Lookup:   drawLookupView(window, renderer, hospital, "a"); break;
                    case Screen::Timeline: drawTimelineView(window, renderer, hospital); break;
                    case Screen::Stats:    drawStatsView(window, renderer, hospital); break;
                }
                window.display();
            }
            shot.update(window);
            std::string path = shotDir + "/" + names[i] + ".png";
            if (shot.copyToImage().saveToFile(path))
                std::cout << "wrote " << path << "\n";
            else
                std::cerr << "could not write " << path << "\n";
        }
        return 0;
    }

    while (window.isOpen()) {
        // --- input ---
        while (const std::optional event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) {
                window.close();
            } else if (const auto *key = event->getIf<sf::Event::KeyPressed>()) {
                switch (key->code) {
                    case sf::Keyboard::Key::Escape:
                        window.close();
                        break;
                    case sf::Keyboard::Key::Tab:
                        // Cycle Hospital -> Lookup -> Timeline -> Stats.
                        screen = (screen == Screen::Hospital) ? Screen::Lookup
                               : (screen == Screen::Lookup)   ? Screen::Timeline
                               : (screen == Screen::Timeline) ? Screen::Stats
                                                              : Screen::Hospital;
                        break;
                    case sf::Keyboard::Key::Right:
                        hospital.stepTick();                 // one minute
                        break;
                    case sf::Keyboard::Key::Down:
                        for (int i = 0; i < 60; i++)         // one hour
                            hospital.stepTick();
                        break;
                    case sf::Keyboard::Key::Up:
                        hospital.skipToNextEvent();          // Addition 3
                        break;
                    case sf::Keyboard::Key::Backspace:
                        if (screen == Screen::Lookup && !query.empty())
                            query.pop_back();
                        break;
                    default:
                        break;
                }
            } else if (const auto *typed = event->getIf<sf::Event::TextEntered>()) {
                // Letters and spaces go to the search box, nowhere else.
                if (screen == Screen::Lookup) {
                    char32_t c = typed->unicode;
                    if (c >= 32 && c < 127 && query.size() < 24)
                        query.push_back((char)c);
                }
            }
        }

        // --- draw ---
        window.clear(sf::Color(18, 20, 26));
        drawChrome(window, renderer, hospital, screen);
        switch (screen) {
            case Screen::Hospital: drawHospitalView(window, renderer, hospital); break;
            case Screen::Lookup:   drawLookupView(window, renderer, hospital, query); break;
            case Screen::Timeline: drawTimelineView(window, renderer, hospital); break;
            case Screen::Stats:    drawStatsView(window, renderer, hospital); break;
        }
        window.display();
    }
    return 0;
}
