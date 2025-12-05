#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <stdbool.h>
#include <string.h>
#include <unistd.h>

#define N 6
#define MAX_CAGES 50
#define MAX_CAGE_CELLS 4

typedef struct {
    int target;
    char operation; // '+', '-', '*', '/', or '=' (for single cells)
    int cellsCount;
    int row[MAX_CAGE_CELLS];
    int col[MAX_CAGE_CELLS];
} Cage;

Cage cages[MAX_CAGES];
int grid[N][N]; // Stores the Latin Square solution for generation, cleared for solver
int M = 0; // Number of cages
int cageIndex[N][N];
bool visited[N][N];

int dr[] = {-1, 1, 0, 0};
int dc[] = {0, 0, -1, 1};

// Fisher-Yates shuffle
void shuffleArray(int arr[], int size) {
    for (int i = size - 1; i > 0; i--) {
        int j = rand() % (i + 1);
        int temp = arr[i];
        arr[i] = arr[j];
        arr[j] = temp;
    }
}

// Checks Latin Square rules for a placement
bool isLatinSquareValidPlacement(int testGrid[N][N], int row, int col, int num) {
    for (int c = 0; c < N; c++) {
        if (testGrid[row][c] == num && c != col) return false;
    }
    for (int r = 0; r < N; r++) {
        if (testGrid[r][col] == num && r != row) return false;
    }
    return true;
}

// Recursive backtracking to generate a random Latin Square
bool generateRandomLatinSquareRecursive(int currentGrid[N][N], int row, int col) {
    if (col == N) {
        col = 0;
        row++;
    }
    if (row == N) { // Base case: grid filled
        return true;
    }

    int numbers[N];
    for (int i = 0; i < N; i++) numbers[i] = i + 1;
    shuffleArray(numbers, N);

    for (int i = 0; i < N; i++) {
        int num = numbers[i];
        if (isLatinSquareValidPlacement(currentGrid, row, col, num)) {
            currentGrid[row][col] = num;
            if (generateRandomLatinSquareRecursive(currentGrid, row, col + 1)) {
                return true;
            }
            currentGrid[row][col] = 0; // Backtrack
        }
    }
    return false;
}

// Initialise grid with a RANDOM Latin Square
void initialiseGrid(int grid[N][N]) {
    for (int i = 0; i < N; i++) {
        for (int j = 0; j < N; j++) {
            grid[i][j] = 0; // Clear grid
        }
    }
    if (!generateRandomLatinSquareRecursive(grid, 0, 0)) {
        assert(false && "Failed to generate a random Latin Square!");
    }
}

// Generates KenKen cages, operations, and targets
void generateCages() {
    for (int i = 0; i < N; i++) {
        for (int j = 0; j < N; j++) {
            cageIndex[i][j] = -1;
            visited[i][j] = false;
        }
    }
    M = 0;

    for (int i = 0; i < N; i++) {
        for (int j = 0; j < N; j++) {
            if (visited[i][j] == false) {
                assert(M < MAX_CAGES);

                cages[M].cellsCount = 0;
                cages[M].row[0] = i;
                cages[M].col[0] = j;
                cages[M].cellsCount += 1;
                visited[i][j] = true;
                cageIndex[i][j] = M;

                int targetCageSize = 1 + rand() % MAX_CAGE_CELLS;

                int queueR[N*N];
                int queueC[N*N];
                int head = 0;
                int tail = 0;

                queueR[tail] = i;
                queueC[tail] = j;
                tail++;

                while (head < tail && cages[M].cellsCount < targetCageSize) {
                    int currR = queueR[head];
                    int currC = queueC[head];
                    head++;

                    for (int k = 0; k < 4; k++) {
                        int newR = currR + dr[k];
                        int newC = currC + dc[k];

                        if (newR >= 0 && newR < N && newC >= 0 && newC < N ) {
                            if (visited[newR][newC] == false) {
                                if (cages[M].cellsCount < targetCageSize && cages[M].cellsCount < MAX_CAGE_CELLS) {
                                    cages[M].row[cages[M].cellsCount] = newR;
                                    cages[M].col[cages[M].cellsCount] = newC;
                                    cages[M].cellsCount++;
                                    visited[newR][newC] = true;
                                    cageIndex[newR][newC] = M;

                                    queueR[tail] = newR;
                                    queueC[tail] = newC;
                                    tail++;
                                    if (cages[M].cellsCount == targetCageSize) {
                                        break;
                                    }
                                }
                            }
                        }
                    }
                }
                M++;
            }
        }
    }

    for (int i = 0; i < M; i++) {
        if (cages[i].cellsCount == 1) {
            cages[i].operation = '=';
            cages[i].target = grid[cages[i].row[0]][cages[i].col[0]];
        }
        else if (cages[i].cellsCount == 2) {
            int val1 = grid[cages[i].row[0]][cages[i].col[0]];
            int val2 = grid[cages[i].row[1]][cages[i].col[1]];

            char tempPossibleOps[4];
            int validOpCount = 0;

            tempPossibleOps[validOpCount++] = '+';
            tempPossibleOps[validOpCount++] = '*';

            if (val1 != val2) tempPossibleOps[validOpCount++] = '-';
            if (val1 != 0 && val2 != 0 && (val1 % val2 == 0 || val2 % val1 == 0)) tempPossibleOps[validOpCount++] = '/';

            cages[i].operation = tempPossibleOps[rand() % validOpCount];

            switch (cages[i].operation) {
                case '+': cages[i].target = val1 + val2; break;
                case '*': cages[i].target = val1 * val2; break;
                case '-': cages[i].target = abs(val1 - val2); break;
                case '/': cages[i].target = (val1 > val2) ? (val1 / val2) : (val2 / val1); break;
            }
        }
        else { // 3 or more cells
            char ops[] = {'+', '*'};
            cages[i].operation = ops[rand() % 2];

            if (cages[i].operation == '+') {
                int sum = 0;
                for (int j = 0; j < cages[i].cellsCount; j++) sum += grid[cages[i].row[j]][cages[i].col[j]];
                cages[i].target = sum;
            } else { // Must be '*'
                int product = 1;
                for (int j = 0; j < cages[i].cellsCount; j++) product *= grid[cages[i].row[j]][cages[i].col[j]];
                cages[i].target = product;
            }
        }
    }
}

// Writes the KenKen puzzle data into an HTML file with a GUI
void writeKenKenHtmlFile(const char* filename) {
    FILE *fp = fopen(filename, "w");
    if (fp == NULL) {
        fprintf(stderr, "Error: Could not open file %s for writing.\n", filename);
        return;
    }

    fprintf(fp, "<!DOCTYPE html>\n");
    fprintf(fp, "<html lang=\"en\">\n");
    fprintf(fp, "<head>\n");
    fprintf(fp, "    <meta charset=\"UTF-8\">\n");
    fprintf(fp, "    <meta name=\"viewport\" content=\"width=device-width, initial-scale=1.0\">\n");
    fprintf(fp, "    <title>KenKen Puzzle</title>\n");
    fprintf(fp, "    <script src=\"https://cdn.tailwindcss.com\"></script>\n");
    fprintf(fp, "    <style>\n");
    fprintf(fp, "        body { font-family: 'Inter', sans-serif; display: flex; flex-direction: column; justify-content: center; align-items: center; min-height: 100vh; background-color: #f3f4f6; margin: 0; padding: 20px; box-sizing: border-box; }\n");
    fprintf(fp, "        .grid-container { display: grid; border: 3px solid #000; box-shadow: 0 4px 6px rgba(0, 0, 0, 0.1); border-radius: 0.5rem; background-color: white; margin-bottom: 20px; }\n");
    fprintf(fp, "        .grid-cell { position: relative; display: flex; align-items: center; justify-content: center; width: 75px; height: 75px; font-size: 2.5rem; font-weight: bold; border-width: 1px; border-style: solid; border-color: #000; overflow: hidden; box-sizing: border-box; }\n");
    fprintf(fp, "        .clue { position: absolute; top: 2px; left: 5px; font-size: 0.75rem; font-weight: bold; }\n");
    fprintf(fp, "        .cell-value { font-size: 1.8rem; color: #333; }\n"); // Styled for initial emptiness, will be filled
    fprintf(fp, "        .solve-button { padding: 10px 20px; background-color: #4CAF50; color: white; border: none; border-radius: 5px; cursor: pointer; font-size: 1rem; box-shadow: 0 2px 4px rgba(0, 0, 0, 0.2); transition: background-color 0.3s ease; }\n");
    fprintf(fp, "        .solve-button:hover { background-color: #45a049; }\n");
    fprintf(fp, "        @media (max-width: 768px) { .grid-cell { width: 60px; height: 60px; font-size: 2rem; } .clue { font-size: 0.6rem; } .cell-value { font-size: 1.5rem; } .grid-container { width: fit-content !important; height: fit-content !important; } }\n");
    fprintf(fp, "    </style>\n");
    fprintf(fp, "</head>\n");
    fprintf(fp, "<body>\n");
    fprintf(fp, "    <div id=\"kenken-board\"></div>\n");
    fprintf(fp, "    <button id=\"solve-button\" class=\"solve-button\">Solve Puzzle</button>\n"); // Added solve button
    fprintf(fp, "    <script>\n");
    fprintf(fp, "        const N_GUI = %d;\n", N);
    fprintf(fp, "        const CAGES_GUI_RAW = [\n");
    for (int i = 0; i < M; i++) {
        fprintf(fp, "            { target: %d, operation: '%c', cells: [", cages[i].target, cages[i].operation);
        for (int j = 0; j < cages[i].cellsCount; j++) {
            fprintf(fp, "{r:%d,c:%d}", cages[i].row[j], cages[i].col[j]);
            if (j < cages[i].cellsCount - 1) fprintf(fp, ", ");
        }
        fprintf(fp, "] }");
        if (i < M - 1) fprintf(fp, ",\n"); else fprintf(fp, "\n");
    }
    fprintf(fp, "        ];\n");
    // Embed the solution grid into JavaScript (will be used by the solve button)
    fprintf(fp, "        const SOLUTION_GRID = [\n");
    for (int r = 0; r < N; r++) {
        fprintf(fp, "            [");
        for (int c = 0; c < N; c++) {
            fprintf(fp, "%d", grid[r][c]);
            if (c < N - 1) fprintf(fp, ", ");
        }
        fprintf(fp, "]%s\n", (r < N - 1 ? "," : ""));
    }
    fprintf(fp, "        ];\n");


    fprintf(fp, "        function preprocessKenKenData(N, rawCages) {\n");
    fprintf(fp, "            const cages = [];\n");
    fprintf(fp, "            const cageIndexMap = Array(N).fill(null).map(() => Array(N).fill(-1));\n");
    fprintf(fp, "            \n");
    fprintf(fp, "            rawCages.sort((a, b) => {\n");
    fprintf(fp, "                const aMinR = Math.min(...a.cells.map(cell => cell.r));\n");
    fprintf(fp, "                const aMinC = Math.min(...a.cells.map(cell => cell.c));\n");
    fprintf(fp, "                const bMinR = Math.min(...b.cells.map(cell => cell.r));\n");
    fprintf(fp, "                const bMinC = Math.min(...b.cells.map(cell => cell.c));\n");
    fprintf(fp, "                if (aMinR !== bMinR) return aMinR - bMinR;\n");
    fprintf(fp, "                return aMinC - bMinC;\n");
    fprintf(fp, "            });\n");
    fprintf(fp, "\n");

    fprintf(fp, "            rawCages.forEach((cage, cageId) => {\n");
    fprintf(fp, "                let minR = N;\n");
    fprintf(fp, "                let minC = N;\n");
    fprintf(fp, "                const cellsInCage = [];\n");
    fprintf(fp, "                cage.cells.forEach(cell => {\n");
    fprintf(fp, "                    cageIndexMap[cell.r][cell.c] = cageId;\n");
    fprintf(fp, "                    cellsInCage.push({ r: cell.r, c: cell.c });\n");
    fprintf(fp, "                    if (cell.r < minR) {\n");
    fprintf(fp, "                        minR = cell.r;\n");
    fprintf(fp, "                        minC = cell.c;\n");
    fprintf(fp, "                    } else if (cell.r === minR) {\n");
    fprintf(fp, "                        if (cell.c < minC) {\n");
    fprintf(fp, "                            minC = cell.c;\n");
    fprintf(fp, "                        }\n");
    fprintf(fp, "                    }\n");
    fprintf(fp, "                });\n");
    fprintf(fp, "                cages.push({\n");
    fprintf(fp, "                    ...cage,\n");
    fprintf(fp, "                    id: cageId,\n");
    fprintf(fp, "                    minR,\n");
    fprintf(fp, "                    minC,\n");
    fprintf(fp, "                    cells: cellsInCage,\n");
    fprintf(fp, "                });\n");
    fprintf(fp, "            });\n");
    fprintf(fp, "            return { N, cages, cageIndexMap };\n");
    fprintf(fp, "        }\n");

    fprintf(fp, "        function renderKenKenBoard() {\n");
    fprintf(fp, "            const { N, cages, cageIndexMap } = preprocessKenKenData(N_GUI, CAGES_GUI_RAW);\n");
    fprintf(fp, "            const boardContainer = document.getElementById('kenken-board');\n");
    fprintf(fp, "            boardContainer.className = 'grid-container';\n");
    fprintf(fp, "            boardContainer.style.gridTemplateColumns = `repeat(${N}, 1fr)`;\n");
    fprintf(fp, "            boardContainer.style.width = `${N * 75}px`;\n");
    fprintf(fp, "            boardContainer.style.height = `${N * 75}px`;\n");

    fprintf(fp, "            for (let r = 0; r < N; r++) {\n");
    fprintf(fp, "                for (let c = 0; c < N; c++) {\n");
    fprintf(fp, "                    const cellDiv = document.createElement('div');\n");
    fprintf(fp, "                    cellDiv.className = 'grid-cell';\n");
    fprintf(fp, "                    cellDiv.id = `cell-%d-%d`;\n", 0, 0); // placeholder; will be replaced dynamically in JS
    fprintf(fp, "                    const currentCageId = cageIndexMap[r][c];\n");
    fprintf(fp, "                    const currentCage = cages[currentCageId];\n");

    fprintf(fp, "                    let borderTopWidth = '1px';\n");
    fprintf(fp, "                    let borderRightWidth = '1px';\n");
    fprintf(fp, "                    let borderBottomWidth = '1px';\n");
    fprintf(fp, "                    let borderLeftWidth = '1px';\n");

    fprintf(fp, "                    if (r === 0 || (r > 0 && cageIndexMap[r - 1][c] !== currentCageId)) {\n");
    fprintf(fp, "                        borderTopWidth = '3px';\n");
    fprintf(fp, "                    }\n");
    fprintf(fp, "                    if (c === N - 1 || (c < N - 1 && cageIndexMap[r][c + 1] !== currentCageId)) {\n");
    fprintf(fp, "                        borderRightWidth = '3px';\n");
    fprintf(fp, "                    }\n");
    fprintf(fp, "                    if (r === N - 1 || (r < N - 1 && cageIndexMap[r + 1][c] !== currentCageId)) {\n");
    fprintf(fp, "                        borderBottomWidth = '3px';\n");
    fprintf(fp, "                    }\n");
    fprintf(fp, "                    if (c === 0 || (c > 0 && cageIndexMap[r][c - 1] !== currentCageId)) {\n");
    fprintf(fp, "                        borderLeftWidth = '3px';\n");
    fprintf(fp, "                    }\n");

    fprintf(fp, "                    cellDiv.style.borderTopWidth = borderTopWidth;\n");
    fprintf(fp, "                    cellDiv.style.borderRightWidth = borderRightWidth;\n");
    fprintf(fp, "                    cellDiv.style.borderBottomWidth = borderBottomWidth;\n");
    fprintf(fp, "                    cellDiv.style.borderLeftWidth = borderLeftWidth;\n");

    fprintf(fp, "                    if (r === currentCage.minR && c === currentCage.minC) {\n");
    fprintf(fp, "                        const clueSpan = document.createElement('span');\n");
    fprintf(fp, "                        clueSpan.className = 'clue';\n");
    fprintf(fp, "                        let operationSymbol = currentCage.operation;\n");
    fprintf(fp, "                        if (currentCage.operation === '+' && currentCage.cells.length === 1) {\n");
    fprintf(fp, "                            operationSymbol = '';\n");
    fprintf(fp, "                        }\n");
    fprintf(fp, "                        clueSpan.textContent = currentCage.target + operationSymbol;\n");
    fprintf(fp, "                        cellDiv.appendChild(clueSpan);\n");
    fprintf(fp, "                    }\n");

    // Initially, the value span is empty
    fprintf(fp, "                    const valueSpan = document.createElement('span');\n");
    fprintf(fp, "                    valueSpan.className = 'cell-value';\n");
    fprintf(fp, "                    // valueSpan.textContent = SOLUTION_GRID[r][c]; // Don't set initially\n");
    fprintf(fp, "                    cellDiv.appendChild(valueSpan);\n");

    fprintf(fp, "                    boardContainer.appendChild(cellDiv);\n");
    fprintf(fp, "                }\n");
    fprintf(fp, "            }\n");
    fprintf(fp, "        }\n");

    // New JavaScript function to solve the puzzle (fill in numbers)
    fprintf(fp, "        function solvePuzzleInHtml() {\n");
    fprintf(fp, "            for (let r = 0; r < N_GUI; r++) {\n");
    fprintf(fp, "                for (let c = 0; c < N_GUI; c++) {\n");
    fprintf(fp, "                    const cellDiv = document.getElementById(`cell-${r}-${c}`);\n");
    fprintf(fp, "                    if (cellDiv) {\n");
    fprintf(fp, "                        const valueSpan = cellDiv.querySelector('.cell-value');\n");
    fprintf(fp, "                        if (valueSpan) {\n");
    fprintf(fp, "                            valueSpan.textContent = SOLUTION_GRID[r][c];\n");
    fprintf(fp, "                        }\n");
    fprintf(fp, "                    }\n");
    fprintf(fp, "                }\n");
    fprintf(fp, "            }\n");
    fprintf(fp, "            document.getElementById('solve-button').disabled = true; // Disable button after solving\n");
    fprintf(fp, "        }\n");

    fprintf(fp, "        window.onload = function() {\n");
    fprintf(fp, "            renderKenKenBoard();\n");
    fprintf(fp, "            const solveButton = document.getElementById('solve-button');\n");
    fprintf(fp, "            if (solveButton) {\n");
    fprintf(fp, "                solveButton.addEventListener('click', solvePuzzleInHtml);\n");
    fprintf(fp, "            }\n");
    fprintf(fp, "        };\n");
    fprintf(fp, "    </script>\n");
    fprintf(fp, "</body>\n");
    fprintf(fp, "</html>\n");

    fclose(fp);
    printf("Generated KenKen puzzle HTML file: %s\n", filename);
    printf("Open this file in your web browser to view the puzzle!\n");
}

// Solver Helper Functions
bool isRowValid(int row) {
    bool seen[N + 1];
    for (int k = 0; k <= N; k++) {
        seen[k] = false;
    }
    for (int col = 0; col < N; col++) {
        int val = grid[row][col];
        if (val == 0) continue;
        if (val < 1 || val > N || seen[val]) return false;
        seen[val] = true;
    }
    return true;
}

bool isColValid(int col) {
    bool seen[N + 1];
    for (int k = 0; k <= N; k++) {
        seen[k] = false;
    }
    for (int row = 0; row < N; row++) {
        int val = grid[row][col];
        if (val == 0) continue;
        if (val < 1 || val > N || seen[val]) return false;
        seen[val] = true;
    }
    return true;
}

// Check cage constraint
bool isCageValid(Cage currentCage) {
    int values[MAX_CAGE_CELLS];
    int count = 0;
    bool all_cells_filled = true;

    for (int i = 0; i < currentCage.cellsCount; i++) {
        int r = currentCage.row[i];
        int c = currentCage.col[i];
        int val = grid[r][c];

        if (val == 0) {
            all_cells_filled = false;
            continue;
        }
        values[count++] = val;
    }

    if (!all_cells_filled) {
        if (currentCage.operation == '+') {
            int sum = 0;
            for (int i = 0; i < count; i++) sum += values[i];
            return sum <= currentCage.target;
        }
        if (currentCage.operation == '*') {
            int prod = 1;
            for (int i = 0; i < count; i++) prod *= values[i];
            return prod <= currentCage.target;
        }
        return true;
    }

    if (currentCage.operation == '+') {
        int sum = 0;
        for (int i = 0; i < count; i++) sum += values[i];
        return sum == currentCage.target;
    }
    if (currentCage.operation == '*') {
        int prod = 1;
        for (int i = 0; i < count; i++) prod *= values[i];
        return prod == currentCage.target;
    }
    if (currentCage.operation == '-') {
        if (count != 2) return false;
        return abs(values[0] - values[1]) == currentCage.target;
    }
    if (currentCage.operation == '/') {
        if (count != 2) return false;
        return (values[0] % values[1] == 0 && values[0] / values[1] == currentCage.target) ||
               (values[1] % values[0] == 0 && values[1] / values[0] == currentCage.target);
    }
    if (currentCage.operation == '=') {
        return count == 1 && values[0] == currentCage.target;
    }
    return false;
}

// Checks if placing a number at (row, col) makes the board valid
bool isValidPlacement(int row, int col) {
    if (!isRowValid(row)) return false;
    if (!isColValid(col)) return false;

    for (int i = 0; i < M; i++) {
        if (!isCageValid(cages[i])) return false;
    }
    return true;
}

// Finds the next empty cell to fill
bool findNextEmpty(int *row, int *col) {
    for (int r = 0; r < N; r++) {
        for (int c = 0; c < N; c++) {
            if (grid[r][c] == 0) {
                *row = r;
                *col = c;
                return true;
            }
        }
    }
    return false;
}

// Recursive backtracking solver
bool solveRecursive() {
    int row, col;
    if (!findNextEmpty(&row, &col)) {
        return true; // Puzzle is solved
    }

    for (int num = 1; num <= N; num++) {
        grid[row][col] = num;
        if (isValidPlacement(row, col)) {
            if (solveRecursive()) {
                return true;
            }
        }
        grid[row][col] = 0; // Backtrack
    }
    return false;
}

// Main Solve Function
bool solveKenKenPuzzle() {
    for (int i = 0; i < N; i++) {
        for (int j = 0; j < N; j++) {
            grid[i][j] = 0; // Initialize empty board for solver
        }
    }

    printf("Attempting to solve KenKen puzzle...\n");
    if (solveRecursive()) {
        printf("KenKen puzzle solved! See the generated HTML file for the solution.\n");
        return true;
    } else {
        printf("No solution found for this KenKen puzzle.\n");
        return false;
    }
}

int main() {
    srand(time(NULL) ^ getpid()); // Seed the random number generator

    initialiseGrid(grid);     // Generates a random Latin Square (the solution)
    generateCages();          // Generates cages, operations, and targets based on this solution

    writeKenKenHtmlFile("kenken_puzzle.html"); // Generates HTML with puzzle & solution

    solveKenKenPuzzle(); // (Optional: solves and prints confirmation to console)

    return 0;
}
