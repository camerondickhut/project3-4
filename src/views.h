/*
 * views.h - SFML screens for the simulation.
 *
 * CS 201 Project #3/#4 - Nota Hospital Simulation
 *
 * Four screens, switched with Tab:
 *   Hospital  - the waiting room and who is being treated   (Project 3)
 *   Lookup    - search patients and doctors by name         (Project 3)
 *   Timeline  - doctor shifts across a 24-hour day          (Addition 4)
 *   Stats     - counters, average waits, event log          (Addition 4)
 *
 * The views only read simulation state; they never change scheduling.
 */
#ifndef VIEWS_H
#define VIEWS_H

#include <SFML/Graphics.hpp>
#include <string>

#include "hospital.h"

// Which screen is showing.
enum class Screen { Hospital, Lookup, Timeline, Stats };

/*
 * Renderer
 * Owns the font and the small drawing helpers every screen shares.
 */
class Renderer {
public:
    /*
     * load
     * Finds a usable font on this machine.
     * Output: true if a font was loaded; false means text cannot be drawn.
     */
    bool load();

    /*
     * text
     * Draws a line of text.
     * Input:  w - target window; s - the string; x, y - top-left position;
     *         size - character size; color - fill colour.
     * Output: none (void).
     */
    void text(sf::RenderWindow &w, const std::string &s, float x, float y,
              unsigned size, sf::Color color);

    /*
     * box
     * Draws a filled rectangle, optionally outlined.
     * Input:  w - target window; x, y - top-left; width, height - size;
     *         fill - fill colour; outline - border colour (transparent for none).
     * Output: none (void).
     */
    void box(sf::RenderWindow &w, float x, float y, float width, float height,
             sf::Color fill, sf::Color outline = sf::Color::Transparent);

    const sf::Font &font() const { return font_; }

private:
    sf::Font font_;
};

/*
 * conditionColor
 * Input:  condition - a level 0..10.
 * Output: green for healthy through red for critical, so the waiting
 *         room can be read at a glance.
 */
sf::Color conditionColor(int condition);

/* Each screen's draw routine. All take the window, the shared renderer
 * and the simulation; none of them modify it. */

void drawHospitalView(sf::RenderWindow &w, Renderer &r, const Hospital &h);
void drawLookupView(sf::RenderWindow &w, Renderer &r, const Hospital &h,
                    const std::string &query);
void drawTimelineView(sf::RenderWindow &w, Renderer &r, const Hospital &h);
void drawStatsView(sf::RenderWindow &w, Renderer &r, const Hospital &h);

/*
 * drawChrome
 * Draws the title bar shared by every screen: clock, screen name, the
 * tab strip and the key hints.
 * Input:  w, r - window and renderer; h - simulation; screen - current view.
 * Output: none (void).
 */
void drawChrome(sf::RenderWindow &w, Renderer &r, const Hospital &h, Screen screen);

#endif
