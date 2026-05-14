#include "workshop.hpp"

#include <algorithm>
#include <climits>
#include <cstdio>
#include <fstream>
#include <sstream>

using std::string;
using std::vector;
using std::ifstream;
using std::istringstream;
using std::deque;

void stripCR(string& s)
{
    if (!s.empty() && s.back() == '\r')
        s.pop_back();
}

void printErrorAndExit(const string& line)
{
    std::fprintf(stderr, "Error in line: %s\n", line.c_str());
    std::exit(EXIT_FAILURE);
}

int Workshop::chooseMachine() const
{
    int best = 0;
    long long bestWait = machines[0].waitTime;
    for (int j = 1; j < N; ++j)
        if (machines[j].waitTime < bestWait)
        {
            bestWait = machines[j].waitTime;
            best = j;
        }
    return best;
}

void Workshop::load(const string& filename)
{
    ifstream in(filename);
    if (!in.is_open())
    {
        std::fprintf(stderr, "Cannot open file: %s\n", filename.c_str());
        std::exit(EXIT_FAILURE);
    }

    string line;
    auto read_non_empty_line = [&]() -> bool {
        while (std::getline(in, line))
        {
            stripCR(line);
            if (!line.empty())
                return true;
        }
        return false;
    };

    if (!read_non_empty_line())
        printErrorAndExit("");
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
        M = static_cast<int>(a);
        N = static_cast<int>(b);
    }

    if (M >= 2)
    {
        T.assign(M - 1, vector<long long>(N));
        for (int i = 0; i < M - 1; ++i)
        {
            if (!read_non_empty_line())
                printErrorAndExit("");
            istringstream iss(line);
            for (int j = 0; j < N; ++j)
            {
                long long t;
                if (!(iss >> t))
                    printErrorAndExit(line);
                if (t < 0 || t > 10000)
                    printErrorAndExit(line);
                T[i][j] = t;
            }
            string extra;
            if (iss >> extra)
                printErrorAndExit(line);
        }
    }

    machines.assign(N, Machine());
    int idx = 0;
    for (int j = 0; j < N; ++j)
    {
        if (!read_non_empty_line())
            printErrorAndExit("");
        istringstream iss(line);
        long long q;
        if (!(iss >> q))
            printErrorAndExit(line);
        if (q < 0)
            printErrorAndExit(line);
        for (long long p = 0; p < q; ++p)
        {
            long long a;
            if (!(iss >> a))
                printErrorAndExit(line);
            if (M < 2 || a < 0 || a > M - 2)
                printErrorAndExit(line);
            int k = idx++;
            itemType.push_back(static_cast<int>(a));
            machines[j].queue.push_back(k);
            machines[j].waitTime += T[a][j];
        }
        string extra;
        if (iss >> extra)
            printErrorAndExit(line);
    }

    S = idx;
}

void Workshop::run()
{
    if (S == 0)
    {
        std::printf("stop 0\n");
        return;
    }

    long long currentTime = 0;
    bool firstIteration = true;

    while (readyCount < S)
    {
        if (!firstIteration)
        {
            long long nextTime = LLONG_MAX;
            for (int j = 0; j < N; ++j)
                if (machines[j].currentItem != -1)
                    nextTime = std::min(nextTime, machines[j].finishTime);
            if (nextTime == LLONG_MAX)
                break;
            currentTime = nextTime;
        }
        firstIteration = false;

        vector<string> finishMessages, startMessages, waitMessages, readyMessages;
        bool progress = true;

        while (progress)
        {
            progress = false;

            for (int j = 0; j < N; ++j)
            {
                if (machines[j].currentItem != -1 && machines[j].finishTime == currentTime)
                {
                    int k = machines[j].currentItem;
                    int stage = itemType[k];

                    char buf[256];
                    std::snprintf(buf, sizeof(buf), "finish %lld %d %d %d",
                                  currentTime, k, stage, j);
                    finishMessages.push_back(buf);

                    machines[j].currentItem = -1;
                    machines[j].finishTime = -1;

                    if (stage == M - 2)
                    {
                        itemType[k] = M - 1;
                        ++readyCount;
                        std::snprintf(buf, sizeof(buf), "ready %lld %d %d",
                                      currentTime, k, j);
                        readyMessages.push_back(buf);
                    }
                    else
                    {
                        itemType[k] = stage + 1;
                        int bestMachine = chooseMachine();
                        int pos = static_cast<int>(machines[bestMachine].queue.size());
                        machines[bestMachine].queue.push_back(k);
                        machines[bestMachine].waitTime += T[stage + 1][bestMachine];
                        std::snprintf(buf, sizeof(buf), "wait %lld %d %d %d %d",
                                      currentTime, k, stage + 1, bestMachine, pos);
                        waitMessages.push_back(buf);
                    }
                    progress = true;
                }
            }

            for (int j = 0; j < N; ++j)
            {
                if (machines[j].currentItem == -1 && !machines[j].queue.empty())
                {
                    int k = machines[j].queue.front();
                    machines[j].queue.pop_front();
                    int stage = itemType[k];
                    machines[j].waitTime -= T[stage][j];
                    machines[j].currentItem = k;
                    machines[j].finishTime = currentTime + T[stage][j];

                    char buf[256];
                    std::snprintf(buf, sizeof(buf), "start %lld %d %d %d",
                                  currentTime, k, stage, j);
                    startMessages.push_back(buf);
                    progress = true;
                }
            }
        }

        for (const auto& msg : finishMessages)
            std::printf("%s\n", msg.c_str());
        for (const auto& msg : startMessages)
            std::printf("%s\n", msg.c_str());
        for (const auto& msg : waitMessages)
            std::printf("%s\n", msg.c_str());
        for (const auto& msg : readyMessages)
            std::printf("%s\n", msg.c_str());
    }

    std::printf("stop %lld\n", currentTime);
}