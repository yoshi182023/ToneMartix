#pragma once

#include "Demos/DrawRectangle.h"
#include "Demos/Sample.h"
#include "StringInstrument.h"
#include "GUI/SimpleTest.h"

/* Type that maintains a Tone Matrix, reacts to mouse movement,
 * handles graphics, and sends data to the computer speakers.
 */
class ToneMatrix {
public:
    /* Creates a Tone Matrix whose grid is gridSize x gridSize and
     * where each light in the matrix has size lightSize x lightSize.
     * The lightSize parameter just determines the size, in pixels,
     * of each light in the grid. This constructor should use the constants
     * kDefaultTopRowColor and kDefaultBottomRowColor defined in ToneMatrix.cpp
     * to initialize the color gradient for the lights in the matrix.
     */
    ToneMatrix(int gridSize, int lightSize);

    /* This constructor does the same thing as the one above, but initializes
     * the color gradient using the provided topRowColor and bottomRowColor
     * parameters.
     */
    ToneMatrix(int gridSize, int lightSize,
               Color topRowColor, Color bottomRowColor);

    /* Frees all memory allocated by the ToneMatrix type. */
    ~ToneMatrix();

    /* Reacts to the mouse being pressed at a given location.
     * Specifically, this toggles the state of the light under the
     * mouse.
     */
    void mousePressed(int mouseX, int mouseY);

    /* Reacts to the mouse being dragged at a given location (moved
     * while pressed). Specifically, this updates the light under the
     * mouse to match the state of the light where the mouse was
     * first pressed.
     */
    void mouseDragged(int mouseX, int mouseY);

    /* Draws the Tone Matrix to the screen. */
    void draw() const;

    /* Produces the next sound sample from the Tone Matrix. */
    Sample nextSample();

    /* Resizes the underlying grid of lights. New lights default
     * to being turned off; old lights retain their previous
     * values. Old instruments are preserved. The color gradient is
     * recomputed so that the top and bottom rows in the new matrix
     * will have the top-row and bottom-row colors that were used
     * when the constructor was first called. The left-to-right
     * scan of the grid resets back to the leftmost column, as if
     * the Tone Matrix was being created anew.
     */
    void resize(int newGridSize);
    void buildGradient(Color topRowColor, Color bottomRowColor);

private:
    int _gridSize;
    int _lightSize;
    bool* _grid = nullptr;
    StringInstrument* _instruments = nullptr;
    Color* _colorGradient = nullptr;

    bool _lastActionWasOn;
    int _currentColumn = 0;
    int _samplesElapsed = 0;


    int _samplesSinceLastPluck = 0;
    /* Friendly reminder to follow the convention of adding an underscore
     * in front of any private member variables you declare!
     */
    void initializeToneMatrix(int gridSize, int lightSize, Color topRowColor, Color bottomRowColor);

    /* Allow SimpleTest test cases to read private fields. */
    ALLOW_TEST_ACCESS();
};
