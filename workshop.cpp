#include "workshop.hpp"

#include <algorithm>
#include <climits>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>

using std::string;
using std::vector;
using std::ifstream;
using std::istringstream;

void stripCR(string& s) {
    if (!s.empty() && s.back() == '\r') s.pop_back();
}

void printErrorAndExit(const string& line) {
    std::printf("%s\n", line.c_str());
    std::exit(0);
}

int Workshop::chooseMachine() const {
    int bestJ = 0;
    long long bestWT = machines[0].waitTime;
    for (int j = 1; j < N; j++) {
        if (machines[j].waitTime < bestWT) {
            bestWT = machines[j].waitTime;
            bestJ = j;
        }
    }
    return bestJ;
}

void Workshop::load(const string& filename) {
    ifstream in(filename);
    if (!in.is_open()) {
        std::fprintf(stderr, "Cannot open file: %s\n", filename.c_str());
        std::exit(1);
    }

    string line;

    if (!std::getline(in, line)) 
        printErrorAndExit("");
    stripCR(line);
    {
        istringstream iss(line);
        long long a, b;
        string extra;
        if (!(iss >> a >> b))
            printErrorAndExit(line);
        if (iss >> extra)
            printErrorAndExit(line);
        if (a < 1 || a > 100 || b < 1 || b > 100) 
            printErrorAndExit(line);
        M = (int)a;
        N = (int)b;
    }

    if (M >= 2) {
        T.assign(M - 1, vector<long long>(N));
        for (int i = 0; i < M - 1; i++) {
            if (!std::getline(in, line))
                printErrorAndExit("");
            stripCR(line);
            istringstream iss(line);
            for (int j = 0; j < N; j++) {
                long long t;
                if (!(iss >> t))
                    printErrorAndExit(line);
                if (t < 0 || t > 10000)
                    printErrorAndExit(line);
                T[i][j] = t;
            }
            string extra;
            if (iss >> extra) printErrorAndExit(line);
        }
    }

    machines.assign(N, Machine());
    int idx = 0;
    for (int j = 0; j < N; j++) {
        if (!std::getline(in, line)) printErrorAndExit("");
        stripCR(line);
        istringstream iss(line);
        long long q;
        if (!(iss >> q)) printErrorAndExit(line);
        if (q < 0)       printErrorAndExit(line);
        for (long long p = 0; p < q; p++) {
            long long a;
            if (!(iss >> a))
                printErrorAndExit(line);
            if (M < 2 || a < 0 || a > M - 2)
                printErrorAndExit(line);
            int k = idx++;
            itemType.push_back((int)a);
            machines[j].queue.push_back(k);
            machines[j].waitTime += T[a][j];
        }
        string extra;
        if (iss >> extra) printErrorAndExit(line);
    }

    S = idx;
}

void Workshop::run() {
    if (S == 0) {
        std::printf("stop 0\n");
        return;
    }

    long long t = 0;
    bool firstIter = true;

    while (readyCount < S) {
        if (!firstIter) {
            long long nextT = LLONG_MAX;
            for (int j = 0; j < N; j++) {
                if (machines[j].currentItem != -1) {
                    nextT = std::min(nextT, machines[j].finishTime);
                }
            }
            if (nextT == LLONG_MAX) break;
            t = nextT;
        }
        firstIter = false;

        vector<string> finishMsgs, startMsgs, waitMsgs, readyMsgs;

        bool progress = true;
        while (progress) {
            progress = false;

            for (int j = 0; j < N; j++) {
                if (machines[j].currentItem != -1 && machines[j].finishTime == t) {
                    int k = machines[j].currentItem;
                    int i = itemType[k];

                    char buf[256];
                    std::snprintf(buf, sizeof(buf), "finish %lld %d %d %d", t, k, i, j);
                    finishMsgs.push_back(buf);

                    machines[j].currentItem = -1;
                    machines[j].finishTime  = -1;

                    if (i == M - 2) {
                        itemType[k] = M - 1;
                        readyCount++;
                        std::snprintf(buf, sizeof(buf), "ready %lld %d %d", t, k, j);
                        readyMsgs.push_back(buf);
                    } else {
                        itemType[k] = i + 1;
                        int jStar = chooseMachine();
                        int p = (int)machines[jStar].queue.size();
                        machines[jStar].queue.push_back(k);
                        machines[jStar].waitTime += T[i + 1][jStar];
                        std::snprintf(buf, sizeof(buf), "wait %lld %d %d %d %d",
                                      t, k, i + 1, jStar, p);
                        waitMsgs.push_back(buf);
                    }

                    progress = true;
                }
            }

            for (int j = 0; j < N; j++) {
                if (machines[j].currentItem == -1 && !machines[j].queue.empty()) {
                    int k = machines[j].queue.front();
                    machines[j].queue.pop_front();
                    int type = itemType[k];
                    machines[j].waitTime -= T[type][j];
                    machines[j].currentItem = k;
                    machines[j].finishTime  = t + T[type][j];

                    char buf[256];
                    std::snprintf(buf, sizeof(buf), "start %lld %d %d %d", t, k, type, j);
                    startMsgs.push_back(buf);

                    progress = true;
                }
            }
        }

        for (const auto& s : finishMsgs) std::printf("%s\n", s.c_str());
        for (const auto& s : startMsgs)  std::printf("%s\n", s.c_str());
        for (const auto& s : waitMsgs)   std::printf("%s\n", s.c_str());
        for (const auto& s : readyMsgs)  std::printf("%s\n", s.c_str());
    }

    std::printf("stop %lld\n", t);
}