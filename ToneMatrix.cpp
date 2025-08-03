#include "ToneMatrix.h"
#include "Demos/DrawRectangle.h"
#include <cmath>
#include "GUI/Color.h"

using namespace std;

/* These colors define our color gradient for lights that are on. You may
 * change these if desired, as long as all the colors in the gradient remain
 * visually distinct from kLightOffColor.
 *
 * This is Sean's "pink lemonade" color scheme.
 */
const Color kDefaultTopRowColor(250, 250, 100);
const Color kDefaultBottomRowColor(210, 31, 236);

/* Color of a light that is off. */
const Color kLightOffColor(64,  64,  64);

/* Given a row index, returns the frequency of the note played by the
 * instrument at that index.
 *
 * For those of you who are musically inclined: the base frequency is
 * chosen to be a low C. The remaining notes are then repeated major
 * pentatonic scales stacked on top. To see why, note that one half step
 * corresponds to multiplying the frequency by the twelfth root of two.
 * Therefore, multiplying a frequency by pow(2, n / 12.0) corresponds
 * to taking the note n half-steps above the base frequency.
 *
 * Feel free to tinker and tweak these frequencies as an extension.
 * However, don't modify them when working on the base assignment;
 * our test cases make some assumptions based on how they work.
 */
double frequencyForRow(int rowIndex) {
    if (rowIndex < 0) error("Invalid row index: " + to_string(rowIndex));

    /* Pentatonic note offsets from the base note, in number of
     * half steps. Each row lowers the frequency, so we count
     * down by the number of half steps.
     */
    const int kPentatonicSteps[] = {
        0, -3, -5, -8, -10
    };

    /* High C. */
    const double kBaseFrequency = 220 * pow(2, (30.0 + 9.0) / 12.0);

    /* Convert offset to how many octaves down to shift. */
    int octave = rowIndex / 5;

    /* Determine how many half steps we need to shift down. */
    int halfSteps = (-(12 * octave) + kPentatonicSteps[rowIndex % 5]);

    /* Each half step corresponds to scaling the frequency by the twelfth root of
     * two. Therefore, taking a bunch of half steps down is equivalent to
     * multiplying by some power of the twelfth root of two.
     */
    return kBaseFrequency * pow(2.0, halfSteps / 12.0);
}

ToneMatrix::ToneMatrix(int gridSize, int lightSize) {
    // Store the grid dimensions and light size
    _gridSize = gridSize;
    _lightSize = lightSize;
    // Allocate memory for the 2D grid stored as a 1D array
    // Total number of lights = gridSize * gridSize
    _grid = new bool[_gridSize * _gridSize];

    // Initialize all lights to off (false)
    for (int i = 0; i < _gridSize * _gridSize; i++) {
        _grid[i] = false;
    }
    // Allocate memory for the string instruments
    _instruments = new StringInstrument[_gridSize];
    // Initialize each instrument with the appropriate frequency for its row
    for (int row = 0; row < _gridSize; row++) {
        double frequency = frequencyForRow(row);
        _instruments[row] = StringInstrument(frequency);
    }

    _colorGradient = nullptr;
    buildGradient(kDefaultTopRowColor, kDefaultBottomRowColor);

}

void ToneMatrix::buildGradient(Color topRowColor, Color bottomRowColor) {
    if (_colorGradient) {
        delete[] _colorGradient;
    }
    _colorGradient = new Color[_gridSize];
    if (_gridSize == 1) {
        _colorGradient[0] = topRowColor;
        if (_colorGradient[0] == kLightOffColor) {
            error("Color gradient contains kLightOffColor.");
        }
        return;
    }

    for (int row = 0; row < _gridSize; row++) {
        double fraction = static_cast<double>(row) / (_gridSize - 1);

        int red = static_cast<int>(round(topRowColor.red() + fraction * (bottomRowColor.red() - topRowColor.red())));
        int green = static_cast<int>(round(topRowColor.green() + fraction * (bottomRowColor.green() - topRowColor.green())));
        int blue = static_cast<int>(round(topRowColor.blue() + fraction * (bottomRowColor.blue() - topRowColor.blue())));

        Color c(red, green, blue);

        if (c == kLightOffColor) {
            error("Color gradient contains kLightOffColor.");
        }

        _colorGradient[row] = c;
    }
}

ToneMatrix::ToneMatrix(int gridSize, int lightSize,
                       Color topRowColor, Color bottomRowColor) {
    // Store the grid dimensions and light size
    _gridSize = gridSize;
    _lightSize = lightSize;

    // Allocate memory for the 2D grid stored as a 1D array
    // Total number of lights = gridSize * gridSize
    _grid = new bool[_gridSize * _gridSize];

    // Initialize all lights to off (false)
    for (int i = 0; i < _gridSize * _gridSize; i++) {
        _grid[i] = false;
    }

    // Allocate memory for the string instruments (one per row)
    _instruments = new StringInstrument[_gridSize];

    // Initialize each instrument with the appropriate frequency for its row
    for (int row = 0; row < _gridSize; row++) {
        double frequency = frequencyForRow(row);
        _instruments[row] = StringInstrument(frequency);
    }

    // Create the color gradient array
    _colorGradient = new Color[_gridSize];
    if (_colorGradient == nullptr) {
        error("colorGradient is nullptr after constructor");
    }
    buildGradient(topRowColor, bottomRowColor);
}






ToneMatrix::~ToneMatrix() {
    // delete[] _colorGradient;
    // _colorGradient = nullptr;
    delete[] _grid;
    delete[] _instruments;
    delete[] _colorGradient;
}


void ToneMatrix::mousePressed(int mouseX, int mouseY) {
    // Convert mouse coordinates to grid coordinates
    // Each light is _lightSize x _lightSize pixels
    int col = mouseX / _lightSize;
    int row = mouseY / _lightSize;
    if (row >= 0 && row < _gridSize && col >= 0 && col < _gridSize) {
        // Convert 2D grid coordinates to 1D array index
        //  index = row * _gridSize + col
        int index = row * _gridSize + col;
        // Toggle the light state: if it's on, turn it off; if it's off, turn it on
        _grid[index] = !_grid[index];
        // Record the new state for mouseDragged to use
        _lastActionWasOn = _grid[index];
    }
}

void ToneMatrix::mouseDragged(int mouseX, int mouseY) {
    // Convert mouse coordinates to grid coordinates
    int col = mouseX / _lightSize;
    int row = mouseY / _lightSize;

    // Bounds checking (though the assignment says we can assume valid coordinates)
    if (row >= 0 && row < _gridSize && col >= 0 && col < _gridSize) {
        // Convert 2D grid coordinates to 1D array index
        // index = row * _gridSize + col
        int index = row * _gridSize + col;
        // Set the light state to match the last mousePressed action
        _grid[index] = _lastActionWasOn;
    }
}

void ToneMatrix::draw() const {
    if (!_colorGradient) {
        error("draw(): _colorGradient is nullptr");
    }
    if (!_grid) {
        error("draw(): _grid is nullptr");
    }
    for (int row = 0; row < _gridSize; ++row) {
        for (int col = 0; col < _gridSize; ++col) {
            int index = row * _gridSize + col;
            if (index >= _gridSize * _gridSize) {
                error("draw(): index out of bounds");
            }
            Rectangle rect;
            rect.x = col * _lightSize;
            rect.y = row * _lightSize;
            rect.width = _lightSize;
            rect.height = _lightSize;

            Color colorToDraw = kLightOffColor;
            if (_grid[index]) {
                if (row >= _gridSize) {
                    error(" row index out of bounds");
                }
                colorToDraw = _colorGradient[row];
            }
            drawRectangle(rect, colorToDraw);
        }
    }
}

Sample ToneMatrix::nextSample() {
    Sample total = 0;
    if (_samplesSinceLastPluck == 0) {
        for (int row = 0; row < _gridSize; ++row) {
            int index = row * _gridSize + _currentColumn;
            if (_grid[index]) {
                _instruments[row].pluck();
            }
        }
        _currentColumn = (_currentColumn + 1) % _gridSize;
    }

    for (int row = 0; row < _gridSize; ++row) {
        total += _instruments[row].nextSample();
    }

    _samplesSinceLastPluck = (_samplesSinceLastPluck + 1) % 8192;

    return total;
}


void ToneMatrix::resize(int newGridSize) {
        if (newGridSize <= 0) {
            error("Invalid grid size");
        }
        StringInstrument* newInstruments = new StringInstrument[newGridSize];
        // Copy existing instruments
        int instrumentsToCopy = (_gridSize < newGridSize) ? _gridSize : newGridSize;
        for (int i = 0; i < instrumentsToCopy; i++) {
            newInstruments[i] = _instruments[i];
        }
        // Create new instruments for additional rows
        for (int i = instrumentsToCopy; i < newGridSize; i++) {
            double frequency = frequencyForRow(i);
            newInstruments[i] = StringInstrument(frequency);
        }
        delete[] _instruments;
        _instruments = newInstruments;
        bool* newGrid = new bool[newGridSize * newGridSize];
        // Initialize all to false
        for (int i = 0; i < newGridSize * newGridSize; i++) {
            newGrid[i] = false;
        }
        // Copy existing lights
        int rowsToCopy = (_gridSize < newGridSize) ? _gridSize : newGridSize;
        int colsToCopy = (_gridSize < newGridSize) ? _gridSize : newGridSize;
        for (int row = 0; row < rowsToCopy; row++) {
            for (int col = 0; col < colsToCopy; col++) {
                int oldIndex = row * _gridSize + col;
                int newIndex = row * newGridSize + col;
                newGrid[newIndex] = _grid[oldIndex];
            }
        }

        delete[] _grid;
        _grid = newGrid;
        Color topColor = _colorGradient[0];
        Color bottomColor = _colorGradient[_gridSize - 1];

        // Update grid size before rebuilding gradient
        _gridSize = newGridSize;
        buildGradient(topColor, bottomColor);

        _currentColumn = 0;
        _samplesSinceLastPluck = 0;
    }

/* * * * * Test Cases Below This Point * * * * */
#include "GUI/SimpleTest.h"
#include "Demos/AudioSystem.h"
#include "GUI/TextUtils.h"
STUDENT_TEST("Custom Test: Multiple instruments plucked simultaneously") {
    AudioSystem::setSampleRate(44100);

    ToneMatrix matrix(4, 2);

    // Turn on lights in column 0, rows 0 and 2
    matrix.mousePressed(1, 1);  // Position (0,0) -> grid[0]
    matrix.mousePressed(1, 5);  // Position (2,0) -> grid[8]

    EXPECT_EQUAL(matrix._grid[0], true);   // Row 0, Col 0
    EXPECT_EQUAL(matrix._grid[8], true);   // Row 2, Col 0

    // First call should pluck both instruments 0 and 2
    Sample sample = matrix.nextSample();

    // Both instruments should be plucked
    EXPECT_EQUAL(matrix._instruments[0]._cursor, 1);
    EXPECT_EQUAL(matrix._instruments[0]._waveform[1], +0.05);
    EXPECT_EQUAL(matrix._instruments[2]._cursor, 1);
    EXPECT_EQUAL(matrix._instruments[2]._waveform[1], +0.05);

    // Other instruments should remain unplucked
    EXPECT_EQUAL(matrix._instruments[1]._cursor, 1);
    EXPECT_EQUAL(matrix._instruments[1]._waveform[1], 0.0);
    EXPECT_EQUAL(matrix._instruments[3]._cursor, 1);
    EXPECT_EQUAL(matrix._instruments[3]._waveform[1], 0.0);

    // Total sample should be sum of both plucked instruments
    EXPECT_EQUAL(sample, +0.10);  // 0.05 + 0.05
}
STUDENT_TEST("Custom Test: New members initialized correctly") {
    AudioSystem::setSampleRate(44100);
    int gridSize = 8;
    int lightSize = 10;

    ToneMatrix matrix(gridSize, lightSize);
    EXPECT_NOT_EQUAL(matrix._grid, nullptr);
    for (int i = 0; i < gridSize * gridSize; i++) {
        EXPECT_EQUAL(matrix._grid[i], false);
    }

    EXPECT_NOT_EQUAL(matrix._instruments, nullptr);
    for (int i = 0; i < gridSize; i++) {
        EXPECT_NOT_EQUAL(matrix._instruments[i]._waveform, nullptr);
        EXPECT_EQUAL(matrix._instruments[i]._cursor, 0);
    }

}

PROVIDED_TEST("Milestone 1: ToneMatrix constructor stores the light dimensions.") {
    /* Other tests may have changed the sample rate. This is necessary to ensure that
     * the sample rate is set to a value large enough for all StringInstruments can
     * behave correctly.
     */
    AudioSystem::setSampleRate(44100);

    ToneMatrix matrix1(16, 137);
    EXPECT_EQUAL(matrix1._gridSize, 16);
    EXPECT_EQUAL(matrix1._lightSize, 137);

    ToneMatrix matrix2(5, 106);
    EXPECT_EQUAL(matrix2._gridSize, 5);
    EXPECT_EQUAL(matrix2._lightSize, 106);

    /* matrix1 should of course be unchanged. */
    EXPECT_EQUAL(matrix1._gridSize, 16);
    EXPECT_EQUAL(matrix1._lightSize, 137);
}

PROVIDED_TEST("Milestone 1: ToneMatrix constructor sets instrument frequencies.") {
    AudioSystem::setSampleRate(44100);

    ToneMatrix matrix(16, 137);
    EXPECT_NOT_EQUAL(matrix._instruments, nullptr);

    /* Check that the frequencies are right by computing what they should be and comparing
     * against the expected value.
     */
    for (int i = 0; i < 16; i++) {
        EXPECT_EQUAL(matrix._instruments[i]._length, AudioSystem::sampleRate() / frequencyForRow(i));
    }
}

PROVIDED_TEST("Milestone 1: ToneMatrix constructor initializes lights to off.") {
    AudioSystem::setSampleRate(44100);

    ToneMatrix matrix(13, 137);
    EXPECT_NOT_EQUAL(matrix._grid, nullptr);

    for (int i = 0; i < 13 * 13; i++) {
        EXPECT_EQUAL(matrix._grid[i], false);
    }
}

PROVIDED_TEST("Milestone 1: mousePressed toggles the light at row 0, col 0.") {
    AudioSystem::setSampleRate(44100);

    /* Make each light 2x2. This makes the light at position 2*col + 1, 2*row + 1 dead
     * center in the middle of position (row, col).
     */
    ToneMatrix matrix(14, 2);
    EXPECT_NOT_EQUAL(matrix._grid, nullptr);
    EXPECT_EQUAL(matrix._gridSize, 14);

    /* Light should be off. */
    EXPECT_EQUAL(matrix._grid[0], false);

    /* Pressing at position (1, 1) presses the upper-left corner. It's off, so
     * this should turn it on.
     */
    matrix.mousePressed(1, 1);
    EXPECT_EQUAL(matrix._grid[0], true);

    /* Make sure that every other light is still off. */
    for (int row = 0; row < 14; row++) {
        for (int col = 0; col < 14; col++) {
            /* Skip (0, 0) */
            if (row != 0 || col != 0) {
                EXPECT_EQUAL(matrix._grid[14 * row + col], false);
            }
        }
    }

    /* Do this again, which should turn the light back off. */
    matrix.mousePressed(1, 1);
    EXPECT_EQUAL(matrix._grid[0], false);

    /* Make sure that every other light is still off. */
    for (int row = 0; row < 14; row++) {
        for (int col = 0; col < 14; col++) {
            /* Skip (0, 0) */
            if (row != 0 || col != 0) {
                EXPECT_EQUAL(matrix._grid[14 * row + col], false);
            }
        }
    }
}

PROVIDED_TEST("Milestone 1: mousePressed toggles the light at row 9, col 6.") {
    AudioSystem::setSampleRate(44100);

    /* Make each light 2x2. This makes the light at position 2*col + 1, 2*row + 1 dead
     * center in the middle of position (row, col).
     */
    ToneMatrix matrix(10, 2);
    EXPECT_NOT_EQUAL(matrix._grid, nullptr);

    const int rowIndex = 9;
    const int colIndex = 6;
    const int lightIndex = 10 * rowIndex + colIndex;

    /* Dead center inside the light. */
    const int lightX = 1 + 2 * colIndex;
    const int lightY = 1 + 2 * rowIndex;

    /* Light should be off. */
    EXPECT_EQUAL(matrix._grid[lightIndex], false);

    /* Pressing at position (lightX, lightY) presses the light. It's off, so
     * this should turn it on.
     */
    matrix.mousePressed(lightX, lightY);
    EXPECT_EQUAL(matrix._grid[lightIndex], true);

    /* Make sure that every other light is still off. */
    for (int row = 0; row < 10; row++) {
        for (int col = 0; col < 10; col++) {
            /* Skip (rowIndex, colIndex) */
            if (row != rowIndex || col != colIndex) {
                EXPECT_EQUAL(matrix._grid[10 * row + col], false);
            }
        }
    }

    /* Do this again, which should turn the light back off. */
    matrix.mousePressed(lightX, lightY);
    EXPECT_EQUAL(matrix._grid[lightIndex], false);

    /* Make sure that every other light is still off. */
    for (int row = 0; row < 10; row++) {
        for (int col = 0; col < 10; col++) {
            /* Skip (rowIndex, colIndex) */
            if (row != rowIndex || col != colIndex) {
                EXPECT_EQUAL(matrix._grid[10 * row + col], false);
            }
        }
    }
}
STUDENT_TEST("Color gradient builds properly for 3x3 tone matrix") {
    ToneMatrix tm(3, 120.0, Color(0, 0, 0), Color(255, 255, 255));
    EXPECT_EQUAL(tm._colorGradient[0], Color(0, 0, 0));
    EXPECT_EQUAL(tm._colorGradient[1], Color(128, 128, 128));
    EXPECT_EQUAL(tm._colorGradient[2], Color(255, 255, 255));
}

PROVIDED_TEST("Milestone 1: mousePressed works across the top row.") {
    AudioSystem::setSampleRate(44100);

    /* Make each light 2x2. This makes the light at position 2*col + 1, 2*row + 1 dead
     * center in the middle of position (row, col).
     */
    ToneMatrix matrix(16, 2);
    EXPECT_NOT_EQUAL(matrix._grid, nullptr);

    /* Turn all the lights in the top row on. */
    for (int col = 0; col < 16; col++) {
        /* This is the light at index 0 * 16 + col = col within the grid. */
        const int index = col;

        /* This light should be off. */
        EXPECT_EQUAL(matrix._grid[index], false);

        /* Press at x = 2*col + 1, y = 1 to press the light. */
        matrix.mousePressed(2 * col + 1, 1);
        EXPECT_EQUAL(matrix._grid[index], true);
    }

    /* Make sure everything in the top row is still turned on. */
    for (int col = 0; col < 16; col++) {
        EXPECT_EQUAL(matrix._grid[col], true);
    }

    /* Make sure everything not in row 0 is turned off. */
    for (int row = 1; row < 16; row++) {
        for (int col = 0; col < 16; col++) {
            EXPECT_EQUAL(matrix._grid[16 * row + col], false);
        }
    }

    /* Turn all the lights in the top row back off. */
    for (int col = 0; col < 16; col++) {
        /* This is the light at index 0 * 16 + col = col within the grid. */
        const int index = col;

        /* This light should be on. */
        EXPECT_EQUAL(matrix._grid[index], true);

        /* Press at x = 2*col + 1, y = 1 to press the light. */
        matrix.mousePressed(2 * col + 1, 1);
        EXPECT_EQUAL(matrix._grid[index], false);
    }

    /* Make sure all lights are off. */
    for (int row = 0; row < 16; row++) {
        for (int col = 0; col < 16; col++) {
            EXPECT_EQUAL(matrix._grid[16 * row + col], false);
        }
    }
}

PROVIDED_TEST("Milestone 1: mousePressed works across the leftmost column.") {
    AudioSystem::setSampleRate(44100);

    /* Make each light 2x2. This makes the light at position 2*col + 1, 2*row + 1 dead
     * center in the middle of position (row, col).
     */
    ToneMatrix matrix(16, 2);
    EXPECT_NOT_EQUAL(matrix._grid, nullptr);

    /* Turn all the lights in the leftmost column on. */
    for (int row = 0; row < 16; row++) {
        /* This is the light at index 16 * row + col = 16 * row within the grid. */
        const int index = 16 * row;

        /* This light should be off. */
        EXPECT_EQUAL(matrix._grid[index], false);

        /* Press at x = 1, y = 2*row + 1 to press the light. */
        matrix.mousePressed(1, 2 * row + 1);
        EXPECT_EQUAL(matrix._grid[index], true);
    }

    /* Make sure everything in the leftmost column is still turned on. */
    for (int row = 0; row < 16; row++) {
        EXPECT_EQUAL(matrix._grid[16 * row], true);
    }

    /* Make sure everything not in col 0 is turned off. */
    for (int row = 0; row < 16; row++) {
        for (int col = 1; col < 16; col++) {
            EXPECT_EQUAL(matrix._grid[16 * row + col], false);
        }
    }

    /* Turn all the lights in the leftmost column back off. */
    for (int row = 0; row < 16; row++) {
        /* This is the light at index 16 * row + col = 16 * row within the grid. */
        const int index = 16 * row;

        /* This light should be on. */
        EXPECT_EQUAL(matrix._grid[index], true);

        /* Press at x = 1, y = 2*row + 1 to press the light. */
        matrix.mousePressed(1, 2 * row + 1);
        EXPECT_EQUAL(matrix._grid[index], false);
    }

    /* Make sure all lights are off. */
    for (int row = 0; row < 16; row++) {
        for (int col = 0; col < 16; col++) {
            EXPECT_EQUAL(matrix._grid[16 * row + col], false);
        }
    }
}

PROVIDED_TEST("Milestone 2: Constructor uses color gradient constants.") {
    AudioSystem::setSampleRate(44100);

    /* This test case does not test intermediary colors in the gradient so as
     * not to reveal the exact math required to derive those colors. We cannot
     * hard-code expected values since these constants might be changed prior
     * to submission.
     */

    ToneMatrix matrix1(16, 137);
    EXPECT_NOT_EQUAL(matrix1._colorGradient, nullptr);
    EXPECT_EQUAL(matrix1._colorGradient[0], kDefaultTopRowColor);
    EXPECT_EQUAL(matrix1._colorGradient[15], kDefaultBottomRowColor);

    ToneMatrix matrix2(4, 137);
    EXPECT_NOT_EQUAL(matrix2._colorGradient, nullptr);
    EXPECT_EQUAL(matrix2._colorGradient[0], kDefaultTopRowColor);
    EXPECT_EQUAL(matrix2._colorGradient[3], kDefaultBottomRowColor);

    ToneMatrix matrix3(9, 137);
    EXPECT_NOT_EQUAL(matrix3._colorGradient, nullptr);
    EXPECT_EQUAL(matrix3._colorGradient[0], kDefaultTopRowColor);
    EXPECT_EQUAL(matrix3._colorGradient[8], kDefaultBottomRowColor);
}

PROVIDED_TEST("Milestone 2: Constructor uses provided color gradient parameters (Part 1 of 2).") {
    AudioSystem::setSampleRate(44100);

    /* Lemonade colors. */
    Color lemonade(250, 250, 100);
    Color pinkLemonade(210, 31, 236);

    ToneMatrix matrix1(16, 137, lemonade, pinkLemonade);
    EXPECT_NOT_EQUAL(matrix1._colorGradient, nullptr);
    EXPECT_EQUAL(matrix1._colorGradient[0], lemonade);
    EXPECT_EQUAL(matrix1._colorGradient[1], Color(247, 235, 109));
    EXPECT_EQUAL(matrix1._colorGradient[2], Color(245, 221, 118));
    EXPECT_EQUAL(matrix1._colorGradient[3], Color(242, 206, 127));
    EXPECT_EQUAL(matrix1._colorGradient[4], Color(239, 192, 136));
    EXPECT_EQUAL(matrix1._colorGradient[5], Color(237, 177, 145));
    EXPECT_EQUAL(matrix1._colorGradient[6], Color(234, 162, 154));
    EXPECT_EQUAL(matrix1._colorGradient[7], Color(231, 148, 163));
    EXPECT_EQUAL(matrix1._colorGradient[8], Color(229, 133, 173));
    EXPECT_EQUAL(matrix1._colorGradient[9], Color(226, 119, 182));
    EXPECT_EQUAL(matrix1._colorGradient[10], Color(223, 104, 191));
    EXPECT_EQUAL(matrix1._colorGradient[11], Color(221, 89, 200));
    EXPECT_EQUAL(matrix1._colorGradient[12], Color(218, 75, 209));
    EXPECT_EQUAL(matrix1._colorGradient[13], Color(215, 60, 218));
    EXPECT_EQUAL(matrix1._colorGradient[14], Color(213, 46, 227));
    EXPECT_EQUAL(matrix1._colorGradient[15], pinkLemonade);

    ToneMatrix matrix2(4, 137, lemonade, pinkLemonade);
    EXPECT_NOT_EQUAL(matrix2._colorGradient, nullptr);
    EXPECT_EQUAL(matrix2._colorGradient[0], lemonade);
    EXPECT_EQUAL(matrix2._colorGradient[1], Color(237, 177, 145));
    EXPECT_EQUAL(matrix2._colorGradient[2], Color(223, 104, 191));
    EXPECT_EQUAL(matrix2._colorGradient[3], pinkLemonade);

    ToneMatrix matrix3(9, 137, lemonade, pinkLemonade);
    EXPECT_NOT_EQUAL(matrix3._colorGradient, nullptr);
    EXPECT_EQUAL(matrix3._colorGradient[0], lemonade);
    EXPECT_EQUAL(matrix3._colorGradient[1], Color(245, 223, 117));
    EXPECT_EQUAL(matrix3._colorGradient[2], Color(240, 195, 134));
    EXPECT_EQUAL(matrix3._colorGradient[3], Color(235, 168, 151));
    EXPECT_EQUAL(matrix3._colorGradient[4], Color(230, 141, 168));
    EXPECT_EQUAL(matrix3._colorGradient[5], Color(225, 113, 185));
    EXPECT_EQUAL(matrix3._colorGradient[6], Color(220, 86, 202));
    EXPECT_EQUAL(matrix3._colorGradient[7], Color(215, 58, 219));
    EXPECT_EQUAL(matrix3._colorGradient[8], pinkLemonade);
}

PROVIDED_TEST("Milestone 2: Constructor uses provided color gradient parameters (Part 2 of 2).") {
    AudioSystem::setSampleRate(44100);

    /* Sunset colors. */
    Color sunsetTopRowColor(210, 255, 255);
    Color sunsetBottomRowColor(210, 31, 100);

    ToneMatrix matrix1(16, 137, sunsetTopRowColor, sunsetBottomRowColor);
    EXPECT_NOT_EQUAL(matrix1._colorGradient, nullptr);
    EXPECT_EQUAL(matrix1._colorGradient[0], sunsetTopRowColor);
    EXPECT_EQUAL(matrix1._colorGradient[1], Color(210, 240, 245));
    EXPECT_EQUAL(matrix1._colorGradient[2], Color(210, 225, 234));
    EXPECT_EQUAL(matrix1._colorGradient[3], Color(210, 210, 224));
    EXPECT_EQUAL(matrix1._colorGradient[4], Color(210, 195, 214));
    EXPECT_EQUAL(matrix1._colorGradient[5], Color(210, 180, 203));
    EXPECT_EQUAL(matrix1._colorGradient[6], Color(210, 165, 193));
    EXPECT_EQUAL(matrix1._colorGradient[7], Color(210, 150, 183));
    EXPECT_EQUAL(matrix1._colorGradient[8], Color(210, 136, 172));
    EXPECT_EQUAL(matrix1._colorGradient[9], Color(210, 121, 162));
    EXPECT_EQUAL(matrix1._colorGradient[10], Color(210, 106, 152));
    EXPECT_EQUAL(matrix1._colorGradient[11], Color(210, 91, 141));
    EXPECT_EQUAL(matrix1._colorGradient[12], Color(210, 76, 131));
    EXPECT_EQUAL(matrix1._colorGradient[13], Color(210, 61, 121));
    EXPECT_EQUAL(matrix1._colorGradient[14], Color(210, 46, 110));
    EXPECT_EQUAL(matrix1._colorGradient[15], sunsetBottomRowColor);

    ToneMatrix matrix2(4, 137, sunsetTopRowColor, sunsetBottomRowColor);
    EXPECT_NOT_EQUAL(matrix2._colorGradient, nullptr);
    EXPECT_EQUAL(matrix2._colorGradient[0], sunsetTopRowColor);
    EXPECT_EQUAL(matrix2._colorGradient[1], Color(210, 180, 203));
    EXPECT_EQUAL(matrix2._colorGradient[2], Color(210, 106, 152));
    EXPECT_EQUAL(matrix2._colorGradient[3], sunsetBottomRowColor);

    ToneMatrix matrix3(9, 137, sunsetTopRowColor, sunsetBottomRowColor);
    EXPECT_NOT_EQUAL(matrix3._colorGradient, nullptr);
    EXPECT_EQUAL(matrix3._colorGradient[0], sunsetTopRowColor);
    EXPECT_EQUAL(matrix3._colorGradient[1], Color(210, 227, 236));
    EXPECT_EQUAL(matrix3._colorGradient[2], Color(210, 199, 216));
    EXPECT_EQUAL(matrix3._colorGradient[3], Color(210, 171, 197));
    EXPECT_EQUAL(matrix3._colorGradient[4], Color(210, 143, 178));
    EXPECT_EQUAL(matrix3._colorGradient[5], Color(210, 115, 158));
    EXPECT_EQUAL(matrix3._colorGradient[6], Color(210, 87, 139));
    EXPECT_EQUAL(matrix3._colorGradient[7], Color(210, 59, 119));
    EXPECT_EQUAL(matrix3._colorGradient[8], sunsetBottomRowColor);
}

PROVIDED_TEST("Milestone 2: Generate monotone gradient.") {
    AudioSystem::setSampleRate(44100);

    Color lemonade(250, 250, 100);

    ToneMatrix matrix1(16, 137, lemonade, lemonade);
    EXPECT_NOT_EQUAL(matrix1._colorGradient, nullptr);
    EXPECT_EQUAL(matrix1._colorGradient[0], lemonade);
    EXPECT_EQUAL(matrix1._colorGradient[1], lemonade);
    EXPECT_EQUAL(matrix1._colorGradient[2], lemonade);
    EXPECT_EQUAL(matrix1._colorGradient[3], lemonade);
    EXPECT_EQUAL(matrix1._colorGradient[4], lemonade);
    EXPECT_EQUAL(matrix1._colorGradient[5], lemonade);
    EXPECT_EQUAL(matrix1._colorGradient[6], lemonade);
    EXPECT_EQUAL(matrix1._colorGradient[7], lemonade);
    EXPECT_EQUAL(matrix1._colorGradient[8], lemonade);
    EXPECT_EQUAL(matrix1._colorGradient[9], lemonade);
    EXPECT_EQUAL(matrix1._colorGradient[10], lemonade);
    EXPECT_EQUAL(matrix1._colorGradient[11], lemonade);
    EXPECT_EQUAL(matrix1._colorGradient[12], lemonade);
    EXPECT_EQUAL(matrix1._colorGradient[13], lemonade);
    EXPECT_EQUAL(matrix1._colorGradient[14], lemonade);
    EXPECT_EQUAL(matrix1._colorGradient[15], lemonade);

    ToneMatrix matrix2(4, 137, lemonade, lemonade);
    EXPECT_NOT_EQUAL(matrix2._colorGradient, nullptr);
    EXPECT_EQUAL(matrix2._colorGradient[0], lemonade);
    EXPECT_EQUAL(matrix2._colorGradient[1], lemonade);
    EXPECT_EQUAL(matrix2._colorGradient[2], lemonade);
    EXPECT_EQUAL(matrix2._colorGradient[3], lemonade);

    ToneMatrix matrix3(9, 137, lemonade, lemonade);
    EXPECT_NOT_EQUAL(matrix3._colorGradient, nullptr);
    EXPECT_EQUAL(matrix3._colorGradient[0], lemonade);
    EXPECT_EQUAL(matrix3._colorGradient[1], lemonade);
    EXPECT_EQUAL(matrix3._colorGradient[2], lemonade);
    EXPECT_EQUAL(matrix3._colorGradient[3], lemonade);
    EXPECT_EQUAL(matrix3._colorGradient[4], lemonade);
    EXPECT_EQUAL(matrix3._colorGradient[5], lemonade);
    EXPECT_EQUAL(matrix3._colorGradient[6], lemonade);
    EXPECT_EQUAL(matrix3._colorGradient[7], lemonade);
    EXPECT_EQUAL(matrix3._colorGradient[8], lemonade);
}

PROVIDED_TEST("Milestone 2: Repeat of Milestone 1 test, but uses Milestone 2 constructor.") {
    AudioSystem::setSampleRate(44100);

    Color lemonade(250, 250, 100);
    Color pinkLemonade(210, 31, 236);

    /* Make each light 2x2. This makes the light at position 2*col + 1, 2*row + 1 dead
     * center in the middle of position (row, col).
     */
    ToneMatrix matrix(16, 2, lemonade, pinkLemonade);
    EXPECT_NOT_EQUAL(matrix._grid, nullptr);

    /* Turn all the lights in the leftmost column on. */
    for (int row = 0; row < 16; row++) {
        /* This is the light at index 16 * row + col = 16 * row within the grid. */
        const int index = 16 * row;

        /* This light should be off. */
        EXPECT_EQUAL(matrix._grid[index], false);

        /* Press at x = 1, y = 2*row + 1 to press the light. */
        matrix.mousePressed(1, 2 * row + 1);
        EXPECT_EQUAL(matrix._grid[index], true);
    }

    /* Make sure everything in the leftmost column is still turned on. */
    for (int row = 0; row < 16; row++) {
        EXPECT_EQUAL(matrix._grid[16 * row], true);
    }

    /* Make sure everything not in col 0 is turned off. */
    for (int row = 0; row < 16; row++) {
        for (int col = 1; col < 16; col++) {
            EXPECT_EQUAL(matrix._grid[16 * row + col], false);
        }
    }

    /* Turn all the lights in the leftmost column back off. */
    for (int row = 0; row < 16; row++) {
        /* This is the light at index 16 * row + col = 16 * row within the grid. */
        const int index = 16 * row;

        /* This light should be on. */
        EXPECT_EQUAL(matrix._grid[index], true);

        /* Press at x = 1, y = 2*row + 1 to press the light. */
        matrix.mousePressed(1, 2 * row + 1);
        EXPECT_EQUAL(matrix._grid[index], false);
    }

    /* Make sure all lights are off. */
    for (int row = 0; row < 16; row++) {
        for (int col = 0; col < 16; col++) {
            EXPECT_EQUAL(matrix._grid[16 * row + col], false);
        }
    }

    /* Check color gradient. */
    EXPECT_NOT_EQUAL(matrix._colorGradient, nullptr);
    EXPECT_EQUAL(matrix._colorGradient[0], lemonade);
    EXPECT_EQUAL(matrix._colorGradient[1], Color(247, 235, 109));
    EXPECT_EQUAL(matrix._colorGradient[2], Color(245, 221, 118));
    EXPECT_EQUAL(matrix._colorGradient[3], Color(242, 206, 127));
    EXPECT_EQUAL(matrix._colorGradient[4], Color(239, 192, 136));
    EXPECT_EQUAL(matrix._colorGradient[5], Color(237, 177, 145));
    EXPECT_EQUAL(matrix._colorGradient[6], Color(234, 162, 154));
    EXPECT_EQUAL(matrix._colorGradient[7], Color(231, 148, 163));
    EXPECT_EQUAL(matrix._colorGradient[8], Color(229, 133, 173));
    EXPECT_EQUAL(matrix._colorGradient[9], Color(226, 119, 182));
    EXPECT_EQUAL(matrix._colorGradient[10], Color(223, 104, 191));
    EXPECT_EQUAL(matrix._colorGradient[11], Color(221, 89, 200));
    EXPECT_EQUAL(matrix._colorGradient[12], Color(218, 75, 209));
    EXPECT_EQUAL(matrix._colorGradient[13], Color(215, 60, 218));
    EXPECT_EQUAL(matrix._colorGradient[14], Color(213, 46, 227));
    EXPECT_EQUAL(matrix._colorGradient[15], pinkLemonade);
}

PROVIDED_TEST("Milestone 3: mouseDragged turns on all lights in the top row.") {
    AudioSystem::setSampleRate(44100);

    /* Make each light 2x2. This makes the light at position 2*col + 1, 2*row + 1 dead
     * center in the middle of position (row, col).
     */
    ToneMatrix matrix(16, 2);
    EXPECT_NOT_EQUAL(matrix._grid, nullptr);

    /* Press the mouse at (1, 1) to turn on the top-left light. */
    EXPECT_EQUAL(matrix._grid[0], false);
    matrix.mousePressed(1, 1);
    EXPECT_EQUAL(matrix._grid[0], true);

    /* Drag the mouse to (3, 1) to turn on the light at row 0, column 1. */
    EXPECT_EQUAL(matrix._grid[1], false);
    matrix.mouseDragged(3, 1);
    EXPECT_EQUAL(matrix._grid[1], true);

    /* Drag the mouse back to (1, 1). This should not have any effect because
     * the light is already on.
     */
    EXPECT_EQUAL(matrix._grid[0], true);
    matrix.mouseDragged(1, 1);
    EXPECT_EQUAL(matrix._grid[0], true);

    /* Drag the mouse back to (3, 1). This should not have any effect because
     * the light is already on.
     */
    EXPECT_EQUAL(matrix._grid[1], true);
    matrix.mouseDragged(3, 1);
    EXPECT_EQUAL(matrix._grid[1], true);

    /* Drag the mouse across the rest of the top row to turn on all lights. */
    for (int col = 2; col < 16; col++) {
        /* This is the light at index 0 * 16 + col = col within the grid. */
        const int index = col;

        /* This light should be off. */
        EXPECT_EQUAL(matrix._grid[index], false);

        /* Press at x = 2*col + 1, y = 1 to press the light. */
        matrix.mouseDragged(2 * col + 1, 1);
        EXPECT_EQUAL(matrix._grid[index], true);
    }

    /* Make sure everything in the top row is still turned on. */
    for (int col = 0; col < 16; col++) {
        EXPECT_EQUAL(matrix._grid[col], true);
    }

    /* Make sure everything not in row 0 is turned off. */
    for (int row = 1; row < 16; row++) {
        for (int col = 0; col < 16; col++) {
            EXPECT_EQUAL(matrix._grid[16 * row + col], false);
        }
    }

    /* Turn all the lights in the top row back off. Begin by pressing the
     * mouse at row 0, column 15.
     */
    EXPECT_EQUAL(matrix._grid[15], true);
    matrix.mousePressed(2 * 15 + 1, 1);
    EXPECT_EQUAL(matrix._grid[15], false);

    /* Drag the mouse to row 0, column 14, to turn that light off. */
    EXPECT_EQUAL(matrix._grid[14], true);
    matrix.mouseDragged(2 * 14 + 1, 1);
    EXPECT_EQUAL(matrix._grid[14], false);

    /* Drag the mouse back to row 0, column 15, which should have no
     * effect because the light is already off.
     */
    EXPECT_EQUAL(matrix._grid[15], false);
    matrix.mouseDragged(2 * 15 + 1, 1);
    EXPECT_EQUAL(matrix._grid[15], false);

    /* Drag the mouse back to row 0, column 14, which should have no
     * effect because the light is already off.
     */
    EXPECT_EQUAL(matrix._grid[14], false);
    matrix.mouseDragged(2 * 14 + 1, 1);
    EXPECT_EQUAL(matrix._grid[14], false);

    /* Now drag from right to left back across the row to turn all the
     * lights off.
     */
    for (int col = 13; col >= 0; col--) {
        /* This is the light at index 0 * 16 + col = col within the grid. */
        const int index = col;

        /* This light should be on. */
        EXPECT_EQUAL(matrix._grid[index], true);

        /* Press at x = 2*col + 1, y = 1 to press the light. */
        matrix.mousePressed(2 * col + 1, 1);
        EXPECT_EQUAL(matrix._grid[index], false);
    }

    /* Make sure all lights are off. */
    for (int row = 0; row < 16; row++) {
        for (int col = 0; col < 16; col++) {
            EXPECT_EQUAL(matrix._grid[16 * row + col], false);
        }
    }
}

PROVIDED_TEST("Milestone 3: Duplicate 'mouseDragged turns on top row' test with alternate constructor.") {
    AudioSystem::setSampleRate(44100);

    Color lemonade(250, 250, 100);
    Color pinkLemonade(210, 31, 236);

    /* Make each light 2x2. This makes the light at position 2*col + 1, 2*row + 1 dead
     * center in the middle of position (row, col).
     */
    ToneMatrix matrix(16, 2, lemonade, pinkLemonade);
    EXPECT_NOT_EQUAL(matrix._grid, nullptr);

    /* Press the mouse at (1, 1) to turn on the top-left light. */
    EXPECT_EQUAL(matrix._grid[0], false);
    matrix.mousePressed(1, 1);
    EXPECT_EQUAL(matrix._grid[0], true);

    /* Drag the mouse to (3, 1) to turn on the light at row 0, column 1. */
    EXPECT_EQUAL(matrix._grid[1], false);
    matrix.mouseDragged(3, 1);
    EXPECT_EQUAL(matrix._grid[1], true);

    /* Drag the mouse back to (1, 1). This should not have any effect because
     * the light is already on.
     */
    EXPECT_EQUAL(matrix._grid[0], true);
    matrix.mouseDragged(1, 1);
    EXPECT_EQUAL(matrix._grid[0], true);

    /* Drag the mouse back to (3, 1). This should not have any effect because
     * the light is already on.
     */
    EXPECT_EQUAL(matrix._grid[1], true);
    matrix.mouseDragged(3, 1);
    EXPECT_EQUAL(matrix._grid[1], true);

    /* Drag the mouse across the rest of the top row to turn on all lights. */
    for (int col = 2; col < 16; col++) {
        /* This is the light at index 0 * 16 + col = col within the grid. */
        const int index = col;

        /* This light should be off. */
        EXPECT_EQUAL(matrix._grid[index], false);

        /* Press at x = 2*col + 1, y = 1 to press the light. */
        matrix.mouseDragged(2 * col + 1, 1);
        EXPECT_EQUAL(matrix._grid[index], true);
    }

    /* Make sure everything in the top row is still turned on. */
    for (int col = 0; col < 16; col++) {
        EXPECT_EQUAL(matrix._grid[col], true);
    }

    /* Make sure everything not in row 0 is turned off. */
    for (int row = 1; row < 16; row++) {
        for (int col = 0; col < 16; col++) {
            EXPECT_EQUAL(matrix._grid[16 * row + col], false);
        }
    }

    /* Turn all the lights in the top row back off. Begin by pressing the
     * mouse at row 0, column 15.
     */
    EXPECT_EQUAL(matrix._grid[15], true);
    matrix.mousePressed(2 * 15 + 1, 1);
    EXPECT_EQUAL(matrix._grid[15], false);

    /* Drag the mouse to row 0, column 14, to turn that light off. */
    EXPECT_EQUAL(matrix._grid[14], true);
    matrix.mouseDragged(2 * 14 + 1, 1);
    EXPECT_EQUAL(matrix._grid[14], false);

    /* Drag the mouse back to row 0, column 15, which should have no
     * effect because the light is already off.
     */
    EXPECT_EQUAL(matrix._grid[15], false);
    matrix.mouseDragged(2 * 15 + 1, 1);
    EXPECT_EQUAL(matrix._grid[15], false);

    /* Drag the mouse back to row 0, column 14, which should have no
     * effect because the light is already off.
     */
    EXPECT_EQUAL(matrix._grid[14], false);
    matrix.mouseDragged(2 * 14 + 1, 1);
    EXPECT_EQUAL(matrix._grid[14], false);

    /* Now drag from right to left back across the row to turn all the
     * lights off.
     */
    for (int col = 13; col >= 0; col--) {
        /* This is the light at index 0 * 16 + col = col within the grid. */
        const int index = col;

        /* This light should be on. */
        EXPECT_EQUAL(matrix._grid[index], true);

        /* Press at x = 2*col + 1, y = 1 to press the light. */
        matrix.mousePressed(2 * col + 1, 1);
        EXPECT_EQUAL(matrix._grid[index], false);
    }

    /* Make sure all lights are off. */
    for (int row = 0; row < 16; row++) {
        for (int col = 0; col < 16; col++) {
            EXPECT_EQUAL(matrix._grid[16 * row + col], false);
        }
    }

    /* Check color gradient. */
    EXPECT_NOT_EQUAL(matrix._colorGradient, nullptr);
    EXPECT_EQUAL(matrix._colorGradient[0], lemonade);
    EXPECT_EQUAL(matrix._colorGradient[1], Color(247, 235, 109));
    EXPECT_EQUAL(matrix._colorGradient[2], Color(245, 221, 118));
    EXPECT_EQUAL(matrix._colorGradient[3], Color(242, 206, 127));
    EXPECT_EQUAL(matrix._colorGradient[4], Color(239, 192, 136));
    EXPECT_EQUAL(matrix._colorGradient[5], Color(237, 177, 145));
    EXPECT_EQUAL(matrix._colorGradient[6], Color(234, 162, 154));
    EXPECT_EQUAL(matrix._colorGradient[7], Color(231, 148, 163));
    EXPECT_EQUAL(matrix._colorGradient[8], Color(229, 133, 173));
    EXPECT_EQUAL(matrix._colorGradient[9], Color(226, 119, 182));
    EXPECT_EQUAL(matrix._colorGradient[10], Color(223, 104, 191));
    EXPECT_EQUAL(matrix._colorGradient[11], Color(221, 89, 200));
    EXPECT_EQUAL(matrix._colorGradient[12], Color(218, 75, 209));
    EXPECT_EQUAL(matrix._colorGradient[13], Color(215, 60, 218));
    EXPECT_EQUAL(matrix._colorGradient[14], Color(213, 46, 227));
    EXPECT_EQUAL(matrix._colorGradient[15], pinkLemonade);
}

#include "set.h"
#include "Demos/RectangleCatcher.h"
#include "GUI/TextUtils.h"

PROVIDED_TEST("Milestone 4: Draws a grid where all lights are off.") {
    AudioSystem::setSampleRate(44100);

    /* Each cell has size 137 * 137 */
    const int lightSize = 137;
    ToneMatrix matrix(16, lightSize);

    EXPECT_NOT_EQUAL(matrix._grid, nullptr);

    /* RectangleCatcher is a type that captures all rectangles drawn by
     * drawRectangle rather than rendering them to the screen. We'll use
     * this to determine which rectangles are drawn.
     */
    RectangleCatcher catcher;
    matrix.draw();

    /* Scan the rectangles. Confirm that...
     *
     * 1. We didn't get any duplicates.
     * 2. Every rectangle's coordinates are a multiple of lightSize.
     * 3. Every rectangle upper-corner is within the box [0, 0] x [lightSize * 15, lightSize * 15].
     * 4. Every rectangle has width and height equal to lightSize.
     * 5. Every light is given the OFF color.
     */
    Set<DrawnRectangle> drawn;
    for (int i = 0; i < catcher.numDrawn(); i++) {
        /* Check for duplicates. */
        if (drawn.contains(catcher[i])) {
            SHOW_ERROR(format("Duplicate rectangle drawn: %s", catcher[i]));
        }
        drawn += catcher[i];

        /* Check that x and y coordinates are multiples of the light size. */
        auto rectangle = catcher[i].rectangle;
        EXPECT_EQUAL(rectangle.x % lightSize, 0);
        EXPECT_EQUAL(rectangle.y % lightSize, 0);

        /* Check that everything is within the appropriate bounding box. */
        EXPECT_GREATER_THAN_OR_EQUAL_TO(rectangle.x, 0);
        EXPECT_GREATER_THAN_OR_EQUAL_TO(rectangle.y, 0);
        EXPECT_LESS_THAN(rectangle.x, 16 * lightSize);
        EXPECT_LESS_THAN(rectangle.y, 16 * lightSize);

        /* Check the width and height of the rectangles. */
        EXPECT_EQUAL(rectangle.width,  lightSize);
        EXPECT_EQUAL(rectangle.height, lightSize);

        /* Make sure the light is off. */
        auto color = catcher[i].color;
        EXPECT_EQUAL(color, kLightOffColor);
    }

    /* If there are 256 total rectangles, the above constraints ensure that
     * every possible rectangle has been drawn and they've all been drawn
     * once.
     */
    EXPECT_EQUAL(catcher.numDrawn(), 16 * 16);
}

PROVIDED_TEST("Milestone 4: Draws a grid where all lights are on.") {
    AudioSystem::setSampleRate(44100);

    /* Each cell has size 137 * 137 */
    const int lightSize = 137;
    ToneMatrix matrix(16, lightSize);

    EXPECT_NOT_EQUAL(matrix._grid, nullptr);

    /* Turn all the lights on. To do so, press at position (137 * col + 1, 137 * row + 1)
     * for all rows and columns.
     */
    for (int row = 0; row < 16; row++) {
        for (int col = 0; col < 16; col++) {
            matrix.mousePressed(lightSize * col + 1, lightSize * row);
            EXPECT_EQUAL(matrix._grid[16 * row + col], true);
        }
    }


    /* RectangleCatcher is a type that captures all rectangles drawn by
     * drawRectangle rather than rendering them to the screen. We'll use
     * this to determine which rectangles are drawn.
     */
    RectangleCatcher catcher;
    matrix.draw();

    /* Scan the rectangles. Confirm that...
     *
     * 1. We didn't get any duplicates.
     * 2. Every rectangle's coordinates are a multiple of lightSize.
     * 3. Every rectangle upper-corner is within the box [0, 0] x [lightSize * 15, lightSize * 15].
     * 4. Every rectangle has width and height equal to lightSize.
     * 5. Every light is given the ON color.
     */
    Set<DrawnRectangle> drawn;
    for (int i = 0; i < catcher.numDrawn(); i++) {
        /* Check for duplicates. */
        if (drawn.contains(catcher[i])) {
            SHOW_ERROR(format("Duplicate rectangle drawn: %s", catcher[i]));
        }
        drawn += catcher[i];

        /* Check that x and y coordinates are multiples of the light size. */
        auto rectangle = catcher[i].rectangle;
        EXPECT_EQUAL(rectangle.x % lightSize, 0);
        EXPECT_EQUAL(rectangle.y % lightSize, 0);

        /* Check that everything is within the appropriate bounding box. */
        EXPECT_GREATER_THAN_OR_EQUAL_TO(rectangle.x, 0);
        EXPECT_GREATER_THAN_OR_EQUAL_TO(rectangle.y, 0);
        EXPECT_LESS_THAN(rectangle.x, 16 * lightSize);
        EXPECT_LESS_THAN(rectangle.y, 16 * lightSize);

        /* Check the width and height of the rectangles. */
        EXPECT_EQUAL(rectangle.width,  lightSize);
        EXPECT_EQUAL(rectangle.height, lightSize);

        /* Make sure the light is off. */
        auto color = catcher[i].color;
        EXPECT(color != kLightOffColor);
    }

    /* If there are 256 total rectangles, the above constraints ensure that
     * every possible rectangle has been drawn and they've all been drawn
     * once.
     */
    EXPECT_EQUAL(catcher.numDrawn(), 16 * 16);
}

PROVIDED_TEST("Milestone 4: Draws a grid where all lights are on and checks gradient colors.") {
    AudioSystem::setSampleRate(44100);

    Color lemonade(250, 250, 100);
    Color pinkLemonade(210, 31, 236);

    /* Each cell has size 137 * 137 */
    const int lightSize = 137;
    ToneMatrix matrix(16, lightSize, lemonade, pinkLemonade);

    /* Check color gradient. */
    EXPECT_NOT_EQUAL(matrix._colorGradient, nullptr);
    EXPECT_EQUAL(matrix._colorGradient[0], lemonade);
    EXPECT_EQUAL(matrix._colorGradient[1], Color(247, 235, 109));
    EXPECT_EQUAL(matrix._colorGradient[2], Color(245, 221, 118));
    EXPECT_EQUAL(matrix._colorGradient[3], Color(242, 206, 127));
    EXPECT_EQUAL(matrix._colorGradient[4], Color(239, 192, 136));
    EXPECT_EQUAL(matrix._colorGradient[5], Color(237, 177, 145));
    EXPECT_EQUAL(matrix._colorGradient[6], Color(234, 162, 154));
    EXPECT_EQUAL(matrix._colorGradient[7], Color(231, 148, 163));
    EXPECT_EQUAL(matrix._colorGradient[8], Color(229, 133, 173));
    EXPECT_EQUAL(matrix._colorGradient[9], Color(226, 119, 182));
    EXPECT_EQUAL(matrix._colorGradient[10], Color(223, 104, 191));
    EXPECT_EQUAL(matrix._colorGradient[11], Color(221, 89, 200));
    EXPECT_EQUAL(matrix._colorGradient[12], Color(218, 75, 209));
    EXPECT_EQUAL(matrix._colorGradient[13], Color(215, 60, 218));
    EXPECT_EQUAL(matrix._colorGradient[14], Color(213, 46, 227));
    EXPECT_EQUAL(matrix._colorGradient[15], pinkLemonade);

    EXPECT_NOT_EQUAL(matrix._grid, nullptr);

    /* Turn all the lights on. To do so, press at position (137 * col + 1, 137 * row + 1)
     * for all rows and columns.
     */
    for (int row = 0; row < 16; row++) {
        for (int col = 0; col < 16; col++) {
            matrix.mousePressed(lightSize * col + 1, lightSize * row);
            EXPECT_EQUAL(matrix._grid[16 * row + col], true);
        }
    }

    /* RectangleCatcher is a type that captures all rectangles drawn by
     * drawRectangle rather than rendering them to the screen. We'll use
     * this to determine which rectangles are drawn.
     */
    RectangleCatcher catcher;
    matrix.draw();

    /* Scan the rectangles. Confirm that...
     *
     * 1. We didn't get any duplicates.
     * 2. Every rectangle's coordinates are a multiple of lightSize.
     * 3. Every rectangle upper-corner is within the box [0, 0] x [lightSize * 15, lightSize * 15].
     * 4. Every rectangle has width and height equal to lightSize.
     * 5. Every light is given the ON color.
     */
    Set<DrawnRectangle> drawn;
    for (int i = 0; i < catcher.numDrawn(); i++) {
        /* Check for duplicates. */
        if (drawn.contains(catcher[i])) {
            SHOW_ERROR(format("Duplicate rectangle drawn: %s", catcher[i]));
        }
        drawn += catcher[i];

        /* Check that x and y coordinates are multiples of the light size. */
        auto rectangle = catcher[i].rectangle;
        EXPECT_EQUAL(rectangle.x % lightSize, 0);
        EXPECT_EQUAL(rectangle.y % lightSize, 0);

        /* Check that everything is within the appropriate bounding box. */
        EXPECT_GREATER_THAN_OR_EQUAL_TO(rectangle.x, 0);
        EXPECT_GREATER_THAN_OR_EQUAL_TO(rectangle.y, 0);
        EXPECT_LESS_THAN(rectangle.x, 16 * lightSize);
        EXPECT_LESS_THAN(rectangle.y, 16 * lightSize);

        /* Check the width and height of the rectangles. */
        EXPECT_EQUAL(rectangle.width,  lightSize);
        EXPECT_EQUAL(rectangle.height, lightSize);

        /* Make sure the light is off. */
        auto color = catcher[i].color;
        auto expectedColor = matrix._colorGradient[int(rectangle.y / lightSize)];
        EXPECT_EQUAL(color, expectedColor);
    }

    /* If there are 256 total rectangles, the above constraints ensure that
     * every possible rectangle has been drawn and they've all been drawn
     * once.
     */
    EXPECT_EQUAL(catcher.numDrawn(), 16 * 16);
}

PROVIDED_TEST("Milestone 4: Draws a grid with one offset light that's on.") {
    AudioSystem::setSampleRate(44100);

    /* Each cell has size 137 * 137 */
    const int lightSize = 137;
    ToneMatrix matrix(16, lightSize);

    EXPECT_NOT_EQUAL(matrix._grid, nullptr);

    /* Row 9, column 6. */
    const int rowIndex = 9;
    const int colIndex = 6;
    const int lightIndex = 16 * rowIndex + colIndex;

    /* Dead center inside the light. */
    const int lightX = 1 + lightSize * colIndex;
    const int lightY = 1 + lightSize * rowIndex;

    matrix.mousePressed(lightX, lightY);
    EXPECT_EQUAL(matrix._grid[lightIndex], true);

    /* Set up a RectangleCatcher to catch all drawn rectangles. */
    RectangleCatcher catcher;
    matrix.draw();

    /* Confirm we drew 256 rectangles. */
    EXPECT_EQUAL(catcher.numDrawn(), 16 * 16);

    /* Store all rectangles with the ON color. */
    Set<Rectangle> lightsOn;
    for (int i = 0; i < catcher.numDrawn(); i++) {
        if (catcher[i].color != kLightOffColor) {
            lightsOn += catcher[i].rectangle;
        }
    }

    /* There should just be one. */
    EXPECT_EQUAL(lightsOn.size(), 1);
    auto rect = lightsOn.first();

    /* Check its width/height. */
    EXPECT_EQUAL(rect.width,  lightSize);
    EXPECT_EQUAL(rect.height, lightSize);

    /* Confirm it's where it should be. */
    EXPECT_EQUAL(rect.x, colIndex * lightSize);
    EXPECT_EQUAL(rect.y, rowIndex * lightSize);
}

PROVIDED_TEST("Milestone 5: First call to nextSample() plucks appropriate strings.") {
    AudioSystem::setSampleRate(44100);

    /* Make each light 2x2. This makes the light at position 2*col + 1, 2*row + 1 dead
     * center in the middle of position (row, col).
     */
    ToneMatrix matrix(16, 2);
    EXPECT_NOT_EQUAL(matrix._grid, nullptr);
    EXPECT_NOT_EQUAL(matrix._instruments, nullptr);
    EXPECT_NOT_EQUAL(matrix._instruments[0]._waveform, nullptr);

    /* Press the lights in column 0 in all even-numbered rows. */
    for (int row = 0; row < 16; row += 2) {
        int lightIndex = 16 * row;

        /* Should be off. */
        EXPECT_EQUAL(matrix._grid[lightIndex], false);

        /* Now it's on. */
        matrix.mousePressed(1, 2 * row + 1);
        EXPECT_EQUAL(matrix._grid[lightIndex], true);
    }

    /* Confirm that none of the instruments have been plucked by seeing if
     * the first sound sample in each instrument is 0.
     */
    for (int i = 0; i < 16; i++) {
        EXPECT_EQUAL(matrix._instruments[i]._cursor, 0);
        EXPECT_EQUAL(matrix._instruments[i]._waveform[0], 0);
    }

    /* Get the next sample from the Tone Matrix. There are eight instruments
     * active. Each of them, when plucked, returns +0.05 as its sample. We should
     * therefore have our sample come back as +0.40.
     */
    EXPECT_EQUAL(matrix.nextSample(), +0.40);

    /* Inspect the even-numbered instruments. Each should have a cursor at
     * position 1. The sample there should be equal to +0.05.
     */
    for (int row = 0; row < 16; row += 2) {
        EXPECT_EQUAL(matrix._instruments[row]._cursor, 1);
        EXPECT_EQUAL(matrix._instruments[row]._waveform[1], +0.05);
    }

    /* Inspect the odd-numbered instruments. Their cursors should also have
     * moved forward to position 1, but all the entries should be 0.
     */
    for (int row = 1; row < 16; row += 2) {
        EXPECT_EQUAL(matrix._instruments[row]._cursor, 1);
        EXPECT_EQUAL(matrix._instruments[row]._waveform[0], 0.0);
        EXPECT_EQUAL(matrix._instruments[row]._waveform[1], 0.0);
    }
}

PROVIDED_TEST("Milestone 5: All strings are sampled at each step.") {
    AudioSystem::setSampleRate(44100);

    /* Make each light 2x2. This makes the light at position 2*col + 1, 2*row + 1 dead
     * center in the middle of position (row, col).
     */
    ToneMatrix matrix(16, 2);
    EXPECT_NOT_EQUAL(matrix._grid, nullptr);
    EXPECT_NOT_EQUAL(matrix._instruments, nullptr);
    EXPECT_NOT_EQUAL(matrix._instruments[0]._waveform, nullptr);

    /* Press the lights in column 0 in all even-numbered rows. */
    for (int row = 0; row < 16; row += 2) {
        int lightIndex = 16 * row;

        /* Should be off. */
        EXPECT_EQUAL(matrix._grid[lightIndex], false);

        /* Now it's on. */
        matrix.mousePressed(1, 2 * row + 1);
        EXPECT_EQUAL(matrix._grid[lightIndex], true);
    }

    /* Confirm that none of the instruments have been plucked by seeing if
     * the first sound sample in each instrument is 0.
     */
    for (int i = 0; i < 16; i++) {
        EXPECT_EQUAL(matrix._instruments[i]._cursor, 0);
        EXPECT_EQUAL(matrix._instruments[i]._waveform[0], 0);
    }

    /* Get the next sample from the Tone Matrix. There are eight instruments
     * active. Each of them, when plucked, returns +0.05 as its sample. We should
     * therefore have our sample come back as +0.40.
     */
    EXPECT_EQUAL(matrix.nextSample(), +0.40);

    /* Inspect the even-numbered instruments. Each should have a cursor at
     * position 1. The sample there should be equal to +0.05.
     */
    for (int row = 0; row < 16; row += 2) {
        EXPECT_EQUAL(matrix._instruments[row]._cursor, 1);
        EXPECT_EQUAL(matrix._instruments[row]._waveform[1], +0.05);
    }

    /* Inspect the odd-numbered instruments. Their cursors should also have
     * moved forward to position 1, but all the entries should be 0.
     */
    for (int row = 1; row < 16; row += 2) {
        EXPECT_EQUAL(matrix._instruments[row]._cursor, 1);
        EXPECT_EQUAL(matrix._instruments[row]._waveform[0], 0.0);
        EXPECT_EQUAL(matrix._instruments[row]._waveform[1], 0.0);
    }

    /* Run ten time steps forward, ensuring all the cursors move. */
    for (int i = 2; i < 10; i++) {
        matrix.nextSample();

        for (int row = 0; row < 16; row++) {
            EXPECT_EQUAL(matrix._instruments[row]._cursor, i);
        }
    }
}

PROVIDED_TEST("Milestone 5: Duplicate 'all strings sampled at each step' test with alternate constructor.") {
    AudioSystem::setSampleRate(44100);

    Color lemonade(250, 250, 100);
    Color pinkLemonade(210, 31, 236);

    /* Make each light 2x2. This makes the light at position 2*col + 1, 2*row + 1 dead
     * center in the middle of position (row, col).
     */
    ToneMatrix matrix(16, 2, lemonade, pinkLemonade);
    EXPECT_NOT_EQUAL(matrix._grid, nullptr);
    EXPECT_NOT_EQUAL(matrix._instruments, nullptr);
    EXPECT_NOT_EQUAL(matrix._instruments[0]._waveform, nullptr);

    /* Check color gradient. */
    EXPECT_NOT_EQUAL(matrix._colorGradient, nullptr);
    EXPECT_EQUAL(matrix._colorGradient[0], lemonade);
    EXPECT_EQUAL(matrix._colorGradient[1], Color(247, 235, 109));
    EXPECT_EQUAL(matrix._colorGradient[2], Color(245, 221, 118));
    EXPECT_EQUAL(matrix._colorGradient[3], Color(242, 206, 127));
    EXPECT_EQUAL(matrix._colorGradient[4], Color(239, 192, 136));
    EXPECT_EQUAL(matrix._colorGradient[5], Color(237, 177, 145));
    EXPECT_EQUAL(matrix._colorGradient[6], Color(234, 162, 154));
    EXPECT_EQUAL(matrix._colorGradient[7], Color(231, 148, 163));
    EXPECT_EQUAL(matrix._colorGradient[8], Color(229, 133, 173));
    EXPECT_EQUAL(matrix._colorGradient[9], Color(226, 119, 182));
    EXPECT_EQUAL(matrix._colorGradient[10], Color(223, 104, 191));
    EXPECT_EQUAL(matrix._colorGradient[11], Color(221, 89, 200));
    EXPECT_EQUAL(matrix._colorGradient[12], Color(218, 75, 209));
    EXPECT_EQUAL(matrix._colorGradient[13], Color(215, 60, 218));
    EXPECT_EQUAL(matrix._colorGradient[14], Color(213, 46, 227));
    EXPECT_EQUAL(matrix._colorGradient[15], pinkLemonade);

    /* Press the lights in column 0 in all even-numbered rows. */
    for (int row = 0; row < 16; row += 2) {
        int lightIndex = 16 * row;

        /* Should be off. */
        EXPECT_EQUAL(matrix._grid[lightIndex], false);

        /* Now it's on. */
        matrix.mousePressed(1, 2 * row + 1);
        EXPECT_EQUAL(matrix._grid[lightIndex], true);
    }

    /* Confirm that none of the instruments have been plucked by seeing if
     * the first sound sample in each instrument is 0.
     */
    for (int i = 0; i < 16; i++) {
        EXPECT_EQUAL(matrix._instruments[i]._cursor, 0);
        EXPECT_EQUAL(matrix._instruments[i]._waveform[0], 0);
    }

    /* Get the next sample from the Tone Matrix. There are eight instruments
     * active. Each of them, when plucked, returns +0.05 as its sample. We should
     * therefore have our sample come back as +0.40.
     */
    EXPECT_EQUAL(matrix.nextSample(), +0.40);

    /* Inspect the even-numbered instruments. Each should have a cursor at
     * position 1. The sample there should be equal to +0.05.
     */
    for (int row = 0; row < 16; row += 2) {
        EXPECT_EQUAL(matrix._instruments[row]._cursor, 1);
        EXPECT_EQUAL(matrix._instruments[row]._waveform[1], +0.05);
    }

    /* Inspect the odd-numbered instruments. Their cursors should also have
     * moved forward to position 1, but all the entries should be 0.
     */
    for (int row = 1; row < 16; row += 2) {
        EXPECT_EQUAL(matrix._instruments[row]._cursor, 1);
        EXPECT_EQUAL(matrix._instruments[row]._waveform[0], 0.0);
        EXPECT_EQUAL(matrix._instruments[row]._waveform[1], 0.0);
    }

    /* Run ten time steps forward, ensuring all the cursors move. */
    for (int i = 2; i < 10; i++) {
        matrix.nextSample();

        for (int row = 0; row < 16; row++) {
            EXPECT_EQUAL(matrix._instruments[row]._cursor, i);
        }
    }
}

PROVIDED_TEST("Milestone 5: The 8192nd call to nextSample() after the first plucks strings.") {
    AudioSystem::setSampleRate(44100);

    /* Make each light 2x2. This makes the light at position 2*col + 1, 2*row + 1 dead
     * center in the middle of position (row, col).
     */
    ToneMatrix matrix(16, 2);
    EXPECT_NOT_EQUAL(matrix._grid, nullptr);
    EXPECT_NOT_EQUAL(matrix._instruments, nullptr);
    EXPECT_NOT_EQUAL(matrix._instruments[0]._waveform, nullptr);

    /* Press the lights in column 1 in all even-numbered rows. */
    for (int row = 0; row < 16; row += 2) {
        int lightIndex = 16 * row + 1;

        /* Should be off. */
        EXPECT_EQUAL(matrix._grid[lightIndex], false);

        /* Now it's on. */
        matrix.mousePressed(3, 2 * row + 1);
        EXPECT_EQUAL(matrix._grid[lightIndex], true);
    }

    /* Run time forward for a bit. */
    for (int time = 0; time < 8192; time++) {
        /* None of the instruments were plucked, so there should be
         * no sound.
         */
        EXPECT_EQUAL(matrix.nextSample(), 0.0);

        /* All sound samples in the instruments should still be zero
         * because nothing has been plucked yet.
         */
        for (int i = 0; i < 16; i++) {
            int cursor = matrix._instruments[i]._cursor;
            EXPECT_EQUAL(matrix._instruments[i]._waveform[cursor], 0);
        }
    }

    /* The next call to matrix.nextSample() will move into the first column.
     * When that happens, we should pluck all even-numbered strings.
     */

    /* Get the next sample from the Tone Matrix. There are eight instruments
     * active. Each of them, when plucked, returns +0.05 as its sample. We should
     * therefore have our sample come back as +0.40.
     *
     * If you are failing this test but all the instruments seem to be properly
     * plucked, make sure that you're resetting the cursor for each instrument
     * to 0 when calling pluck(). Otherwise, the cursors of the different
     * instruments might be in arbitrary positions within each waveform and you
     * may have contributions of +0.05 from some plucked strings and -0.05 from
     * others.
     */
    EXPECT_EQUAL(matrix.nextSample(), +0.40);

    /* Inspect the even-numbered instruments. The current sample should
     * be +0.05.
     */
    for (int row = 0; row < 16; row += 2) {
        EXPECT_EQUAL(matrix._instruments[row]._cursor, 1);
        EXPECT_EQUAL(matrix._instruments[row]._waveform[1], +0.05);
    }

    /* Inspect the odd-numbered instruments. The item under their cursors should
     * still be 0 because they haven't been plucked yet.
     */
    for (int row = 1; row < 16; row += 2) {
        int cursor = matrix._instruments[row]._cursor;
        EXPECT_EQUAL(matrix._instruments[row]._waveform[cursor], 0.0);
    }
}

#include <cmath>

PROVIDED_TEST("Milestone 5: Each instrument is plucked at the appropriate time.") {
    AudioSystem::setSampleRate(44100);

    /* Make each light 2x2. This makes the light at position 2*col + 1, 2*row + 1 dead
     * center in the middle of position (row, col).
     */
    ToneMatrix matrix(16, 2);
    EXPECT_NOT_EQUAL(matrix._grid, nullptr);
    EXPECT_NOT_EQUAL(matrix._instruments, nullptr);
    EXPECT_NOT_EQUAL(matrix._instruments[0]._waveform, nullptr);

    /* Press the lights all the way down the main diagonal. This will cause each
     * instrument to be plucked when its column comes up.
     */
    for (int row = 0; row < 16; row++) {
        int lightIndex = 16 * row + row;

        /* Should be off. */
        EXPECT_EQUAL(matrix._grid[lightIndex], false);

        /* Now it's on. */
        matrix.mousePressed(2 * row + 1, 2 * row + 1);
        EXPECT_EQUAL(matrix._grid[lightIndex], true);
    }

    /* Run the Tone Matrix for full sweep-through. */
    for (int i = 0; i < 16; i++) {
        /* This call to nextSample() should pluck the instrument
         * in row i. All previous instruments will have been
         * plucked before this, and all future instruments will
         * not have been plucked.
         */
        matrix.nextSample();

        /* Because of the decay rate, none of the previous instrument
         * amplitudes should be +-0.05. If they were, it means they
         * were plucked.
         */
        for (int before = 0; before < i; before++) {
            /* 'fabs' is "floating-point absolute value." It's basically
             * the absolute value function.
             */
            int cursor = matrix._instruments[before]._cursor;
            Sample amplitude = fabs(matrix._instruments[before]._waveform[cursor]);
            EXPECT_LESS_THAN(amplitude, +0.05);
            EXPECT_GREATER_THAN(amplitude, -0.05);
        }

        /* Confirm instrument in row i is plucked. */
        EXPECT_EQUAL(matrix._instruments[i]._cursor, 1);
        EXPECT_EQUAL(matrix._instruments[i]._waveform[1], +0.05);

        /* Nothing after us should be plucked. */
        for (int after = i + 1; after < 16; after++) {
            int cursor = matrix._instruments[after]._cursor;
            EXPECT_EQUAL(matrix._instruments[after]._waveform[cursor], 0.0);
        }

        /* Advance time forward 8191 steps. */
        for (int time = 0; time < 8191; time++) {
            matrix.nextSample();
        }
    }
}

PROVIDED_TEST("Milestone 5: nextSample() wraps back around to first column.") {
    AudioSystem::setSampleRate(44100);

    /* Make each light 2x2. This makes the light at position 2*col + 1, 2*row + 1 dead
     * center in the middle of position (row, col).
     */
    ToneMatrix matrix(16, 2);
    EXPECT_NOT_EQUAL(matrix._grid, nullptr);
    EXPECT_NOT_EQUAL(matrix._instruments, nullptr);
    EXPECT_NOT_EQUAL(matrix._instruments[0]._waveform, nullptr);

    /* Set only the top-left light to on. */
    matrix.mousePressed(1, 1);
    EXPECT_EQUAL(matrix._grid[0], true);

    /* Run several loops through the full Tone Matrix cycle. */
    for (int loopsThrough = 0; loopsThrough < 10; loopsThrough++) {
        for (int col = 0; col < 16; col++) {
            /* Column 0 will cause the first string to be plucked. */
            if (col == 0) {
                /* Only the first string vibrates, and we just plucked it. */
                EXPECT_EQUAL(matrix.nextSample(), +0.05);

                /* First string should have been plucked. */
                EXPECT_EQUAL(matrix._instruments[0]._cursor, 1);
                EXPECT_EQUAL(matrix._instruments[0]._waveform[1], +0.05);
            }
            /* Otherwise, nothing was plucked. We can't easily calculate what
             * the amplitude of the sample is.
             */
            else {
                matrix.nextSample();
            }

            /* No other strings should have been plucked. */
            for (int row = 1; row < 16; row++) {
                int cursor = matrix._instruments[row]._cursor;
                EXPECT_EQUAL(matrix._instruments[row]._waveform[cursor], 0.0);
            }

            /* Move through 8191 more samples, which gets to the point where we are
             * about to pluck things again.
             */
            for (int time = 0; time < 8191; time++) {
                matrix.nextSample();
            }
        }
    }
}

PROVIDED_TEST("Milestone 6: resize() chooses instruments of correct frequencies.") {
    AudioSystem::setSampleRate(44100);

    /* Initially, a 4x4 grid. */
    ToneMatrix matrix(4, 2);
    EXPECT_NOT_EQUAL(matrix._grid, nullptr);
    EXPECT_NOT_EQUAL(matrix._instruments, nullptr);
    EXPECT_EQUAL(matrix._gridSize, 4);
    EXPECT_EQUAL(matrix._lightSize, 2);

    /* Check the existing frequencies. */
    for (int row = 0; row < 4; row++) {
        EXPECT_EQUAL(matrix._instruments[row]._length, AudioSystem::sampleRate() / frequencyForRow(row));
    }

    /* Now expand up to 20 rows. */
    matrix.resize(20);
    EXPECT_EQUAL(matrix._gridSize, 20);
    EXPECT_EQUAL(matrix._lightSize, 2); // Unchanged

    /* Check the new frequencies. */
    for (int row = 0; row < 20; row++) {
        EXPECT_EQUAL(matrix._instruments[row]._length, AudioSystem::sampleRate() / frequencyForRow(row));
    }

    /* Now resize back down to 3 instruments. */
    matrix.resize(3);
    EXPECT_EQUAL(matrix._gridSize, 3);
    EXPECT_EQUAL(matrix._lightSize, 2); // Unchanged

    /* Check the new frequencies. */
    for (int row = 0; row < 3; row++) {
        EXPECT_EQUAL(matrix._instruments[row]._length, AudioSystem::sampleRate() / frequencyForRow(row));
    }
}

PROVIDED_TEST("Milestone 6: resize() preserves existing instruments.") {
    AudioSystem::setSampleRate(44100);

    /* Make each light 2x2. This makes the light at position 2*col + 1, 2*row + 1 dead
     * center in the middle of position (row, col).
     */
    ToneMatrix matrix(16, 2);
    EXPECT_NOT_EQUAL(matrix._grid, nullptr);
    EXPECT_NOT_EQUAL(matrix._instruments, nullptr);
    EXPECT_NOT_EQUAL(matrix._instruments[0]._waveform, nullptr);

    /* Press the lights all the way down the first column. This will cause all
     * instruments to play on the first call to nextSample().
     */
    for (int row = 0; row < 16; row++) {
        int lightIndex = 16 * row + 0;

        /* Should be off. */
        EXPECT_EQUAL(matrix._grid[lightIndex], false);

        /* Now it's on. */
        matrix.mousePressed(1, 2 * row + 1);
        EXPECT_EQUAL(matrix._grid[lightIndex], true);
    }

    /* Sample the Tone Matrix once to pluck all the instruments. */
    matrix.nextSample();

    /* All instruments should have been plucked, which we can measure
     * by looking at the underlying waveforms.
     */
    for (int row = 0; row < 16; row++) {
        EXPECT_EQUAL(matrix._instruments[row]._cursor, 1);
        EXPECT_EQUAL(matrix._instruments[row]._waveform[1], +0.05);
    }

    /* Now, resize the matrix down from 16 instruments to 8. This should
     * preserve the first eight instruments.
     */
    matrix.resize(8);
    EXPECT_EQUAL(matrix._gridSize, 8);
    EXPECT_EQUAL(matrix._lightSize, 2);

    /* All instruments should have been plucked, which we can measure
     * by looking at the underlying waveforms.
     */
    for (int row = 0; row < 8; row++) {
        EXPECT_EQUAL(matrix._instruments[row]._cursor, 1);
        EXPECT_EQUAL(matrix._instruments[row]._waveform[1], +0.05);
    }
}

PROVIDED_TEST("Milestone 6: resize() extends existing instruments with new ones.") {
    AudioSystem::setSampleRate(44100);

    /* Make each light 2x2. This makes the light at position 2*col + 1, 2*row + 1 dead
     * center in the middle of position (row, col).
     */
    ToneMatrix matrix(8, 2);
    EXPECT_NOT_EQUAL(matrix._grid, nullptr);
    EXPECT_NOT_EQUAL(matrix._instruments, nullptr);
    EXPECT_NOT_EQUAL(matrix._instruments[0]._waveform, nullptr);

    /* Press the lights all the way down the first column. This will cause all
     * instruments to play on the first call to nextSample().
     */
    for (int row = 0; row < 8; row++) {
        int lightIndex = 8 * row + 0;

        /* Should be off. */
        EXPECT_EQUAL(matrix._grid[lightIndex], false);

        /* Now it's on. */
        matrix.mousePressed(1, 2 * row + 1);
        EXPECT_EQUAL(matrix._grid[lightIndex], true);
    }

    /* Sample the Tone Matrix once to pluck all the instruments. */
    matrix.nextSample();

    /* All instruments should have been plucked, which we can measure
     * by looking at the underlying waveforms.
     */
    for (int row = 0; row < 8; row++) {
        EXPECT_EQUAL(matrix._instruments[row]._cursor, 1);
        EXPECT_EQUAL(matrix._instruments[row]._waveform[1], +0.05);
    }

    /* Now, resize the matrix up from 8 instruments to 15. This should leave
     * the first 8 instruments the same and add seven new ones.
     */
    matrix.resize(15);
    EXPECT_EQUAL(matrix._gridSize, 15);
    EXPECT_EQUAL(matrix._lightSize, 2);

    /* First eight instruments should remain plucked. */
    for (int row = 0; row < 8; row++) {
        EXPECT_EQUAL(matrix._instruments[row]._cursor, 1);
        EXPECT_EQUAL(matrix._instruments[row]._waveform[1], +0.05);
    }

    /* Next seven instruments should be unplucked. */
    for (int row = 8; row < 15; row++) {
        EXPECT_EQUAL(matrix._instruments[row]._cursor, 0);
        EXPECT_EQUAL(matrix._instruments[row]._waveform[0], 0.0);
    }
}

PROVIDED_TEST("Milestone 6: Duplicate 'resize() extends existing instruments' test with alternate constructor.") {
    AudioSystem::setSampleRate(44100);

    Color lemonade(250, 250, 100);
    Color pinkLemonade(210, 31, 236);

    /* Make each light 2x2. This makes the light at position 2*col + 1, 2*row + 1 dead
     * center in the middle of position (row, col).
     */
    ToneMatrix matrix(8, 2, lemonade, pinkLemonade);
    EXPECT_NOT_EQUAL(matrix._grid, nullptr);
    EXPECT_NOT_EQUAL(matrix._instruments, nullptr);
    EXPECT_NOT_EQUAL(matrix._instruments[0]._waveform, nullptr);

    /* Check color gradient. */
    EXPECT_NOT_EQUAL(matrix._colorGradient, nullptr);
    EXPECT_EQUAL(matrix._colorGradient[0], lemonade);
    EXPECT_EQUAL(matrix._colorGradient[1], Color(244, 219, 119));
    EXPECT_EQUAL(matrix._colorGradient[2], Color(239, 187, 139));
    EXPECT_EQUAL(matrix._colorGradient[3], Color(233, 156, 158));
    EXPECT_EQUAL(matrix._colorGradient[4], Color(227, 125, 178));
    EXPECT_EQUAL(matrix._colorGradient[5], Color(221, 94, 197));
    EXPECT_EQUAL(matrix._colorGradient[6], Color(216, 62, 217));
    EXPECT_EQUAL(matrix._colorGradient[7], pinkLemonade);

    /* Press the lights all the way down the first column. This will cause all
     * instruments to play on the first call to nextSample().
     */
    for (int row = 0; row < 8; row++) {
        int lightIndex = 8 * row + 0;

        /* Should be off. */
        EXPECT_EQUAL(matrix._grid[lightIndex], false);

        /* Now it's on. */
        matrix.mousePressed(1, 2 * row + 1);
        EXPECT_EQUAL(matrix._grid[lightIndex], true);
    }

    /* Sample the Tone Matrix once to pluck all the instruments. */
    matrix.nextSample();

    /* All instruments should have been plucked, which we can measure
     * by looking at the underlying waveforms.
     */
    for (int row = 0; row < 8; row++) {
        EXPECT_EQUAL(matrix._instruments[row]._cursor, 1);
        EXPECT_EQUAL(matrix._instruments[row]._waveform[1], +0.05);
    }

    /* Now, resize the matrix up from 8 instruments to 15. This should leave
     * the first 8 instruments the same and add seven new ones.
     */
    matrix.resize(15);
    EXPECT_EQUAL(matrix._gridSize, 15);
    EXPECT_EQUAL(matrix._lightSize, 2);

    /* First eight instruments should remain plucked. */
    for (int row = 0; row < 8; row++) {
        EXPECT_EQUAL(matrix._instruments[row]._cursor, 1);
        EXPECT_EQUAL(matrix._instruments[row]._waveform[1], +0.05);
    }

    /* Next seven instruments should be unplucked. */
    for (int row = 8; row < 15; row++) {
        EXPECT_EQUAL(matrix._instruments[row]._cursor, 0);
        EXPECT_EQUAL(matrix._instruments[row]._waveform[0], 0.0);
    }
}

PROVIDED_TEST("Milestone 6: resize() preserves old lights when expanding.") {
    AudioSystem::setSampleRate(44100);

    ToneMatrix matrix(2, 2);
    EXPECT_NOT_EQUAL(matrix._grid, nullptr);
    EXPECT_NOT_EQUAL(matrix._instruments, nullptr);
    EXPECT_NOT_EQUAL(matrix._instruments[0]._waveform, nullptr);
    EXPECT_EQUAL(matrix._gridSize, 2);

    /* Turn every light in the grid on. The grid should now look like
     * this:
     *
     *    ON ON
     *    ON ON
     *
     */
    for (int i = 0; i < 4; i++) {
        matrix._grid[i] = true;
    }

    /* Now resize the grid to dimension 3x3. Preserving the lights
     * should result in a grid that looks like this:
     *
     *    ON ON __
     *    ON ON __
     *    __ __ __
     */
    matrix.resize(3);
    EXPECT_EQUAL(matrix._gridSize, 3);

    EXPECT_EQUAL(matrix._grid[0],  true);
    EXPECT_EQUAL(matrix._grid[1],  true);
    EXPECT_EQUAL(matrix._grid[2], false);
    EXPECT_EQUAL(matrix._grid[3],  true);
    EXPECT_EQUAL(matrix._grid[4],  true);
    EXPECT_EQUAL(matrix._grid[5], false);
    EXPECT_EQUAL(matrix._grid[6], false);
    EXPECT_EQUAL(matrix._grid[7], false);
    EXPECT_EQUAL(matrix._grid[8], false);
}

PROVIDED_TEST("Milestone 6: resize() preserves old lights when contracting.") {
    AudioSystem::setSampleRate(44100);

    ToneMatrix matrix(3, 2);
    EXPECT_NOT_EQUAL(matrix._grid, nullptr);
    EXPECT_NOT_EQUAL(matrix._instruments, nullptr);
    EXPECT_NOT_EQUAL(matrix._instruments[0]._waveform, nullptr);
    EXPECT_EQUAL(matrix._gridSize, 3);

    /* Turn every light in the grid on. The grid should now look like
     * this:
     *
     *    ON ON ON
     *    ON ON ON
     *    ON ON ON
     */
    for (int i = 0; i < 9; i++) {
        matrix._grid[i] = true;
    }

    /* Now resize the grid to dimension 2x2. Preserving the lights
     * should result in a grid that looks like this:
     *
     *    ON ON
     *    ON ON
     */
    matrix.resize(2);
    EXPECT_EQUAL(matrix._gridSize, 2);

    EXPECT_EQUAL(matrix._grid[0],  true);
    EXPECT_EQUAL(matrix._grid[1],  true);
    EXPECT_EQUAL(matrix._grid[2],  true);
    EXPECT_EQUAL(matrix._grid[3],  true);
}

PROVIDED_TEST("Milestone 6: resize() recomputes gradient from constants.") {
    AudioSystem::setSampleRate(44100);

    /* This test case does not test intermediary colors in the gradient so as
     * not to reveal the exact math required to derive those colors. We cannot
     * hard-code expected values since these constants might be changed prior
     * to submission.
     */

    ToneMatrix matrix(9, 137);
    EXPECT_NOT_EQUAL(matrix._colorGradient, nullptr);
    EXPECT_EQUAL(matrix._colorGradient[0], kDefaultTopRowColor);
    EXPECT_EQUAL(matrix._colorGradient[8], kDefaultBottomRowColor);

    matrix.resize(4);
    EXPECT_NOT_EQUAL(matrix._colorGradient, nullptr);
    EXPECT_EQUAL(matrix._colorGradient[0], kDefaultTopRowColor);
    EXPECT_EQUAL(matrix._colorGradient[3], kDefaultBottomRowColor);

    matrix.resize(16);
    EXPECT_NOT_EQUAL(matrix._colorGradient, nullptr);
    EXPECT_EQUAL(matrix._colorGradient[0], kDefaultTopRowColor);
    EXPECT_EQUAL(matrix._colorGradient[15], kDefaultBottomRowColor);
}

PROVIDED_TEST("Milestone 6: resize() recomputes gradient from provided color parameters (Part 1 of 2).") {
    AudioSystem::setSampleRate(44100);

    Color lemonade(250, 250, 100);
    Color pinkLemonade(210, 31, 236);

    ToneMatrix matrix(9, 137, lemonade, pinkLemonade);
    EXPECT_NOT_EQUAL(matrix._colorGradient, nullptr);
    EXPECT_EQUAL(matrix._colorGradient[0], lemonade);
    EXPECT_EQUAL(matrix._colorGradient[1], Color(245, 223, 117));
    EXPECT_EQUAL(matrix._colorGradient[2], Color(240, 195, 134));
    EXPECT_EQUAL(matrix._colorGradient[3], Color(235, 168, 151));
    EXPECT_EQUAL(matrix._colorGradient[4], Color(230, 141, 168));
    EXPECT_EQUAL(matrix._colorGradient[5], Color(225, 113, 185));
    EXPECT_EQUAL(matrix._colorGradient[6], Color(220, 86, 202));
    EXPECT_EQUAL(matrix._colorGradient[7], Color(215, 58, 219));
    EXPECT_EQUAL(matrix._colorGradient[8], pinkLemonade);

    matrix.resize(4);
    EXPECT_NOT_EQUAL(matrix._colorGradient, nullptr);
    EXPECT_EQUAL(matrix._colorGradient[0], lemonade);
    EXPECT_EQUAL(matrix._colorGradient[1], Color(237, 177, 145));
    EXPECT_EQUAL(matrix._colorGradient[2], Color(223, 104, 191));
    EXPECT_EQUAL(matrix._colorGradient[3], pinkLemonade);

    matrix.resize(16);
    EXPECT_NOT_EQUAL(matrix._colorGradient, nullptr);
    EXPECT_EQUAL(matrix._colorGradient[0], lemonade);
    EXPECT_EQUAL(matrix._colorGradient[1], Color(247, 235, 109));
    EXPECT_EQUAL(matrix._colorGradient[2], Color(245, 221, 118));
    EXPECT_EQUAL(matrix._colorGradient[3], Color(242, 206, 127));
    EXPECT_EQUAL(matrix._colorGradient[4], Color(239, 192, 136));
    EXPECT_EQUAL(matrix._colorGradient[5], Color(237, 177, 145));
    EXPECT_EQUAL(matrix._colorGradient[6], Color(234, 162, 154));
    EXPECT_EQUAL(matrix._colorGradient[7], Color(231, 148, 163));
    EXPECT_EQUAL(matrix._colorGradient[8], Color(229, 133, 173));
    EXPECT_EQUAL(matrix._colorGradient[9], Color(226, 119, 182));
    EXPECT_EQUAL(matrix._colorGradient[10], Color(223, 104, 191));
    EXPECT_EQUAL(matrix._colorGradient[11], Color(221, 89, 200));
    EXPECT_EQUAL(matrix._colorGradient[12], Color(218, 75, 209));
    EXPECT_EQUAL(matrix._colorGradient[13], Color(215, 60, 218));
    EXPECT_EQUAL(matrix._colorGradient[14], Color(213, 46, 227));
    EXPECT_EQUAL(matrix._colorGradient[15], pinkLemonade);

    matrix.resize(8);
    EXPECT_NOT_EQUAL(matrix._colorGradient, nullptr);
    EXPECT_EQUAL(matrix._colorGradient[0], lemonade);
    EXPECT_EQUAL(matrix._colorGradient[1], Color(244, 219, 119));
    EXPECT_EQUAL(matrix._colorGradient[2], Color(239, 187, 139));
    EXPECT_EQUAL(matrix._colorGradient[3], Color(233, 156, 158));
    EXPECT_EQUAL(matrix._colorGradient[4], Color(227, 125, 178));
    EXPECT_EQUAL(matrix._colorGradient[5], Color(221, 94, 197));
    EXPECT_EQUAL(matrix._colorGradient[6], Color(216, 62, 217));
    EXPECT_EQUAL(matrix._colorGradient[7], pinkLemonade);
}

PROVIDED_TEST("Milestone 6: resize() recomputes gradient from provided color parameters (Part 2 of 2).") {
    AudioSystem::setSampleRate(44100);

    /* Sunset colors. */
    Color sunsetTopRowColor(210, 255, 255);
    Color sunsetBottomRowColor(210, 31, 100);

    ToneMatrix matrix(9, 137, sunsetTopRowColor, sunsetBottomRowColor);
    EXPECT_NOT_EQUAL(matrix._colorGradient, nullptr);
    EXPECT_EQUAL(matrix._colorGradient[0], sunsetTopRowColor);
    EXPECT_EQUAL(matrix._colorGradient[1], Color(210, 227, 236));
    EXPECT_EQUAL(matrix._colorGradient[2], Color(210, 199, 216));
    EXPECT_EQUAL(matrix._colorGradient[3], Color(210, 171, 197));
    EXPECT_EQUAL(matrix._colorGradient[4], Color(210, 143, 178));
    EXPECT_EQUAL(matrix._colorGradient[5], Color(210, 115, 158));
    EXPECT_EQUAL(matrix._colorGradient[6], Color(210, 87, 139));
    EXPECT_EQUAL(matrix._colorGradient[7], Color(210, 59, 119));
    EXPECT_EQUAL(matrix._colorGradient[8], sunsetBottomRowColor);

    matrix.resize(4);
    EXPECT_NOT_EQUAL(matrix._colorGradient, nullptr);
    EXPECT_EQUAL(matrix._colorGradient[0], sunsetTopRowColor);
    EXPECT_EQUAL(matrix._colorGradient[1], Color(210, 180, 203));
    EXPECT_EQUAL(matrix._colorGradient[2], Color(210, 106, 152));
    EXPECT_EQUAL(matrix._colorGradient[3], sunsetBottomRowColor);

    matrix.resize(16);
    EXPECT_NOT_EQUAL(matrix._colorGradient, nullptr);
    EXPECT_EQUAL(matrix._colorGradient[0], sunsetTopRowColor);
    EXPECT_EQUAL(matrix._colorGradient[1], Color(210, 240, 245));
    EXPECT_EQUAL(matrix._colorGradient[2], Color(210, 225, 234));
    EXPECT_EQUAL(matrix._colorGradient[3], Color(210, 210, 224));
    EXPECT_EQUAL(matrix._colorGradient[4], Color(210, 195, 214));
    EXPECT_EQUAL(matrix._colorGradient[5], Color(210, 180, 203));
    EXPECT_EQUAL(matrix._colorGradient[6], Color(210, 165, 193));
    EXPECT_EQUAL(matrix._colorGradient[7], Color(210, 150, 183));
    EXPECT_EQUAL(matrix._colorGradient[8], Color(210, 136, 172));
    EXPECT_EQUAL(matrix._colorGradient[9], Color(210, 121, 162));
    EXPECT_EQUAL(matrix._colorGradient[10], Color(210, 106, 152));
    EXPECT_EQUAL(matrix._colorGradient[11], Color(210, 91, 141));
    EXPECT_EQUAL(matrix._colorGradient[12], Color(210, 76, 131));
    EXPECT_EQUAL(matrix._colorGradient[13], Color(210, 61, 121));
    EXPECT_EQUAL(matrix._colorGradient[14], Color(210, 46, 110));
    EXPECT_EQUAL(matrix._colorGradient[15], sunsetBottomRowColor);

    matrix.resize(8);
    EXPECT_NOT_EQUAL(matrix._colorGradient, nullptr);
    EXPECT_EQUAL(matrix._colorGradient[0], sunsetTopRowColor);
    EXPECT_EQUAL(matrix._colorGradient[1], Color(210, 223, 233));
    EXPECT_EQUAL(matrix._colorGradient[2], Color(210, 191, 211));
    EXPECT_EQUAL(matrix._colorGradient[3], Color(210, 159, 189));
    EXPECT_EQUAL(matrix._colorGradient[4], Color(210, 127, 166));
    EXPECT_EQUAL(matrix._colorGradient[5], Color(210, 95, 144));
    EXPECT_EQUAL(matrix._colorGradient[6], Color(210, 63, 122));
    EXPECT_EQUAL(matrix._colorGradient[7], sunsetBottomRowColor);
}

PROVIDED_TEST("Milestone 6: resize() resets the left-to-right sweep.") {
    AudioSystem::setSampleRate(44100);

    ToneMatrix matrix(3, 2);
    EXPECT_NOT_EQUAL(matrix._grid, nullptr);
    EXPECT_NOT_EQUAL(matrix._instruments, nullptr);
    EXPECT_NOT_EQUAL(matrix._instruments[0]._waveform, nullptr);
    EXPECT_EQUAL(matrix._gridSize, 3);

    /* Turn on the lights in the second column. */
    matrix._grid[1] = matrix._grid[4] = matrix._grid[7] = true;

    /* Play some sounds for a bit, nothing should be generated. */
    for (int i = 0; i < 1000; i++) {
        EXPECT_EQUAL(matrix.nextSample(), 0);
    }

    /* Resize down to a 2x2 grid. */
    matrix.resize(2);
    EXPECT_EQUAL(matrix._gridSize, 2);

    /* Confirm the lights are as follows:
     *
     *   __ ON
     *   __ ON
     *
     */
    EXPECT_EQUAL(matrix._grid[0], false);
    EXPECT_EQUAL(matrix._grid[1],  true);
    EXPECT_EQUAL(matrix._grid[2], false);
    EXPECT_EQUAL(matrix._grid[3],  true);

    /* Play 8,192 samples. Nothing should happen. */
    for (int i = 0; i < 8192; i++) {
        EXPECT_EQUAL(matrix.nextSample(), 0);
    }

    /* The next one, though, should trigger something. */
    double result = matrix.nextSample();
    EXPECT_GREATER_THAN(result, 0);
}
