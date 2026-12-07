// Project Identifier: 3E33912F8BAA7542FC4A1585D2DB6FE0312615B9

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <limits>
#include <string>
#include <vector>

#include <getopt.h>

using namespace std;

namespace {

const double INF = numeric_limits<double>::infinity();

enum class Area : char { Wild, Wall, Other };

struct Cage {
    int x, y;
    Area area;
};

vector<Cage> cages;

double dist(size_t a, size_t b) {
    double dx = cages[a].x - cages[b].x;
    double dy = cages[a].y - cages[b].y;
    return sqrt(dx * dx + dy * dy);
}

// Part A: wild and other cages may only connect through the wall.
double distSqMST(size_t a, size_t b) {
    Area p = cages[a].area, q = cages[b].area;
    if ((p == Area::Wild && q == Area::Other) || (p == Area::Other && q == Area::Wild))
        return INF;
    double dx = cages[a].x - cages[b].x;
    double dy = cages[a].y - cages[b].y;
    return dx * dx + dy * dy;
}

void printTour(double len, const vector<size_t> &tour) {
    cout << len << '\n';
    for (size_t v : tour)
        cout << v << ' ';
    cout << '\n';
}

// ---------------- Part A ----------------
void runMST() {
    size_t n = cages.size();
    vector<bool> visited(n, false);
    vector<double> d(n, INF);  // squared distance to tree
    vector<size_t> parent(n, 0);
    d[0] = 0;
    double total = 0;
    for (size_t iter = 0; iter < n; ++iter) {
        size_t u = n;
        double best = INF;
        for (size_t v = 0; v < n; ++v)
            if (!visited[v] && d[v] < best) {
                best = d[v];
                u = v;
            }
        if (u == n) {
            cerr << "Cannot construct MST\n";
            exit(1);
        }
        visited[u] = true;
        total += sqrt(best);
        for (size_t v = 0; v < n; ++v)
            if (!visited[v]) {
                double w = distSqMST(u, v);
                if (w < d[v]) {
                    d[v] = w;
                    parent[v] = u;
                }
            }
    }
    cout << total << '\n';
    for (size_t v = 1; v < n; ++v)
        cout << min(v, parent[v]) << ' ' << max(v, parent[v]) << '\n';
}

// ---------------- Part B ----------------
double tourLength(const vector<size_t> &tour) {
    double len = 0;
    for (size_t i = 0; i < tour.size(); ++i)
        len += dist(tour[i], tour[(i + 1) % tour.size()]);
    return len;
}

vector<size_t> fastTour() {
    size_t n = cages.size();
    vector<size_t> tour = {0, 1, 2};
    vector<double> edge = {dist(tour[0], tour[1]), dist(tour[1], tour[2]), dist(tour[2], tour[0])};

    // Arbitrary insertion: O(n^2).
    for (size_t k = 3; k < n; ++k) {
        size_t sz = tour.size();
        size_t bestPos = 0;
        double bestCost = INF, bestIn = 0, bestOut = 0;
        double dIn = dist(tour[0], k);  // dist(a, k); equals last edge's dist(k, b)
        for (size_t i = 0; i < sz; ++i) {
            double dOut = dist(k, i + 1 < sz ? tour[i + 1] : tour[0]);
            double c = dIn + dOut - edge[i];
            if (c < bestCost) {
                bestCost = c;
                bestPos = i + 1;
                bestIn = dIn;
                bestOut = dOut;
            }
            dIn = dOut;
        }
        tour.insert(tour.begin() + static_cast<ptrdiff_t>(bestPos), k);
        edge[bestPos - 1] = bestIn;
        edge.insert(edge.begin() + static_cast<ptrdiff_t>(bestPos), bestOut);
    }

    // 2-opt, keeping tour[0] == 0. Each pass is O(n^2)
    // for (int pass = 0; pass < maxPasses; ++pass) {
        // bool improved = false;
        for (size_t i = 0; i + 2 < n; ++i) {
            size_t a = tour[i], b = tour[i + 1];
            double dab = edge[i];
            for (size_t j = i + 2; j < n; ++j) {
                size_t c = tour[j], d = tour[j + 1 < n ? j + 1 : 0];
                if (d == a) continue;
                // Can't improve even if dist(b, d) == 0; compared squared to skip a sqrt.
                double dcd = edge[j], lim = dab + dcd;
                double dx = double(cages[a].x) - double(cages[c].x);
                double dy = double(cages[a].y) - double(cages[c].y);
                double dac2 = dx * dx + dy * dy;
                if (dac2 >= lim * lim)
                    continue;
                double dac = sqrt(dac2), dbd = dist(b, d);
                if (dac + dbd < dab + dcd - 1e-9) {
                    reverse(tour.begin() + static_cast<ptrdiff_t>(i + 1),
                            tour.begin() + static_cast<ptrdiff_t>(j + 1));
                    reverse(edge.begin() + static_cast<ptrdiff_t>(i + 1),
                            edge.begin() + static_cast<ptrdiff_t>(j));
                    edge[i] = dac;
                    edge[j] = dbd;
                    // improved = true;
                    b = c;
                    dab = dac;
                }
            }
        }
    //     if (!improved)
    //         break;
    // }
    return tour;
}

void runFAST() {
    vector<size_t> tour = fastTour();
    printTour(tourLength(tour), tour);
}

// ---------------- Part C ----------------
class OptTSP {
  public:
    OptTSP() : n(cages.size()), d(n, vector<double>(n)) {
        for (size_t i = 0; i < n; ++i)
            for (size_t j = 0; j < n; ++j)
                d[i][j] = dist(i, j);

        best = fastTour();
        bestLen = tourLength(best);
        path = best;
    }

    void solve() {
        genPerms(1);
        printTour(bestLen, best);
    }

  private:
    size_t n;
    vector<vector<double>> d;
    vector<size_t> path, best;
    double bestLen = 0, cur = 0;
    vector<double> key;
    vector<bool> inTree;

    // MST of path[k..n) plus the two cheapest arms back to the fixed ends.
    bool promising(size_t k) {
        size_t m = n - k;
        if (m < 5) return true;
        double arm1 = INF, arm2 = INF;
        for (size_t i = k; i < n; ++i) {
            arm1 = min(arm1, d[path[0]][path[i]]);
            arm2 = min(arm2, d[path[k - 1]][path[i]]);
        }
        double bound = cur + arm1 + arm2;
        if (bound >= bestLen) return false;

        key.assign(m, INF);
        inTree.assign(m, false);
        key[0] = 0;
        for (size_t it = 0; it < m; ++it) {
            size_t u = 0;
            double bk = INF;
            for (size_t v = 0; v < m; ++v)
                if (!inTree[v] && key[v] < bk) {
                    bk = key[v];
                    u = v;
                }
            inTree[u] = true;
            bound += bk;
            if (bound >= bestLen)
                return false;
            for (size_t v = 0; v < m; ++v)
                if (!inTree[v])
                    key[v] = min(key[v], d[path[k + u]][path[k + v]]);
        }
        return true;
    }

    void genPerms(size_t k) {
        if (k == n) {
            double total = cur + d[path[n - 1]][path[0]];
            if (total < bestLen) {
                bestLen = total;
                best = path;
            }
            return;
        }
        if (!promising(k)) return;
        for (size_t i = k; i < n; ++i) {
            swap(path[k], path[i]);
            double step = d[path[k - 1]][path[k]];
            cur += step;
            if (cur < bestLen) genPerms(k + 1);
            cur -= step;
            swap(path[k], path[i]);
        }
    }
};

void printHelp(const char *prog) {
    cout << "Usage: " << prog << " -m {MST|FASTTSP|OPTTSP} < input\n"
         << "  -m, --mode   MST: minimum spanning tree; FASTTSP: heuristic tour;\n"
         << "               OPTTSP: optimal tour (branch and bound)\n"
         << "  -h, --help   print this message\n";
}

}

int main(int argc, char *argv[]) {
    ios_base::sync_with_stdio(false);
    cout << fixed << setprecision(2);

    string mode;
    option longOpts[] = {{"mode", required_argument, nullptr, 'm'},
                         {"help", no_argument, nullptr, 'h'},
                         {nullptr, 0, nullptr, 0}};
    int c;
    while ((c = getopt_long(argc, argv, "m:h", longOpts, nullptr)) != -1) {
        switch (c) {
        case 'm':
            mode = optarg;
            break;
        case 'h':
            printHelp(argv[0]);
            return 0;
        default:
            cerr << "Error: Invalid command line option\n";
            return 1;
        }
    }
    if (mode.empty()) {
        cerr << "Error: No mode specified\n";
        return 1;
    }
    if (mode != "MST" && mode != "FASTTSP" && mode != "OPTTSP") {
        cerr << "Error: Invalid mode\n";
        return 1;
    }

    size_t n;
    cin >> n;
    cages.resize(n);
    for (Cage &cg : cages) {
        cin >> cg.x >> cg.y;
        if (cg.x < 0 && cg.y < 0)
            cg.area = Area::Wild;
        else if ((cg.x == 0 && cg.y <= 0) || (cg.y == 0 && cg.x <= 0))
            cg.area = Area::Wall;
        else
            cg.area = Area::Other;
    }

    if (mode == "MST")
        runMST();
    else if (mode == "FASTTSP")
        runFAST();
    else
        OptTSP().solve();
    return 0;
}
