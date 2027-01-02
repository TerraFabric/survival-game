#include "vox/physics/Pathfinding.h"

#include "vox/physics/Collision.h"

#include <algorithm>
#include <map>
#include <queue>
#include <utility>

namespace vox
{
    static constexpr int maxSquares = 10000;  // looks at no more than this, so a goal without a way doesn't take forever
    static constexpr float tolerance = 0.01f; // touching a wall is fine, he may stand there already

    // A square of the grid: how many to the right, and how many towards the camera. The grid starts in the middle of the world and
    // not where he stands. So a narrow gap that one search finds is also there for the next one, when he is on his way.
    using Square = std::pair<int, int>;

    // What we know about a square.
    struct Visit
    {
        bool free = true; // does he fit there?
        float cost = 0;   // the shortest way from the start so far
        Square previous;  // where that way comes from
    };

    // A square to look at, and how long the whole way would be if nothing else is in the way.
    struct Candidate
    {
        float estimate;
        float cost;
        Square square;
        bool operator<(const Candidate& other) const { return estimate > other.estimate; } // the queue starts with the shortest
    };

    static float GetFlatDistance(glm::vec3 a, glm::vec3 b)
    {
        return glm::length(glm::vec2(a.x - b.x, a.z - b.z));
    }

    static bool IsFree(const std::vector<Obstacle>& obstacles, const PathRequest& request, glm::vec3 position)
    {
        return IsFree(obstacles, position, request.radius - tolerance, request.height);
    }

    static bool IsLineFree(const std::vector<Obstacle>& obstacles, const PathRequest& request, glm::vec3 from, glm::vec3 to)
    {
        const int steps = static_cast<int>(glm::ceil(glm::distance(from, to) / (request.radius * 0.25f)));
        for (int i = 1; i <= steps; ++i)
            if (!IsFree(obstacles, request, glm::mix(from, to, static_cast<float>(i) / steps))) return false;
        return true;
    }

    // From square to square the way has many small corners. Leaves out those that he can pass in a straight line.
    static std::vector<glm::vec3> Straighten(const std::vector<Obstacle>& obstacles, const PathRequest& request, const std::vector<glm::vec3>& points)
    {
        std::vector<glm::vec3> corners;
        std::size_t current = 0;
        while (current + 1 < points.size())
        {
            std::size_t next = current + 1;
            while (next + 1 < points.size() && IsLineFree(obstacles, request, points[current], points[next + 1])) ++next;
            corners.push_back(points[next]);
            current = next;
        }
        return corners;
    }

    // This is A*: it always goes on with the square where the way so far, plus a straight line to the goal, is the shortest.
    std::vector<glm::vec3> FindPath(Scene& scene, const PathRequest& request)
    {
        const std::vector<Obstacle> obstacles = GetObstacles(scene, request.canPass);
        const float squareSize = request.radius * 0.5f; // small enough that he can't jump over a thin wall
        const float stopDistance = std::max(request.stopDistance, squareSize);

        const Square start(static_cast<int>(glm::round(request.from.x / squareSize)), static_cast<int>(glm::round(request.from.z / squareSize)));
        const auto getPosition = [&](Square square) {
            if (square == start) return request.from; // he is hardly ever exactly in the middle of a square
            return glm::vec3(square.first * squareSize, request.from.y, square.second * squareSize);
        };
        const auto getMissing = [&](Square square) { // the straight line to the goal
            return std::max(GetFlatDistance(getPosition(square), request.to) - stopDistance, 0.0f);
        };

        std::map<Square, Visit> visits;
        std::priority_queue<Candidate> candidates;
        visits[start] = {true, 0, start};
        candidates.push({getMissing(start), 0, start});

        for (int looked = 0; looked < maxSquares && !candidates.empty(); ++looked)
        {
            const Candidate candidate = candidates.top();
            const Square square = candidate.square;
            candidates.pop();
            if (candidate.cost > visits[square].cost) continue; // we have found a shorter way to it since then

            if (getMissing(square) == 0)
            {
                std::vector<glm::vec3> points{getPosition(square)}; // from the goal back to the start
                for (Square back = square; back != start; back = visits[back].previous)
                    points.push_back(getPosition(visits[back].previous));
                if (points.size() == 1) return points; // he is already there
                std::reverse(points.begin(), points.end());
                return Straighten(obstacles, request, points);
            }

            for (int x = -1; x <= 1; ++x)
                for (int z = -1; z <= 1; ++z)
                {
                    const Square neighbor(square.first + x, square.second + z);
                    const float cost = candidate.cost + squareSize * glm::length(glm::vec2(x, z));

                    const auto [known, isNew] = visits.try_emplace(neighbor);
                    Visit& visit = known->second;
                    if (isNew) visit.free = IsFree(obstacles, request, getPosition(neighbor));
                    if (!visit.free || (!isNew && visit.cost <= cost)) continue; // also the square itself

                    visit.cost = cost;
                    visit.previous = square;
                    candidates.push({cost + getMissing(neighbor), cost, neighbor});
                }
        }
        return {};
    }
}