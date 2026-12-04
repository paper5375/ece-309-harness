// src/skills/dep_graph.cpp — YOU IMPLEMENT. Spec §6.2.

#include "skills/dep_graph.h"

#include <algorithm>
#include <queue>
#include <unordered_set>

bool DepGraph::add_node(const std::string& name) {
    // TODO
    return requires_.emplace(name, std::vector<std::string>{}).second;
}

bool DepGraph::add_edge(const std::string& from, const std::string& to) {
    auto iter = requires_.find(from);
    if (iter == requires_.end()) return false;

    auto& reqs = iter->second;
    if (std::find(reqs.begin(), reqs.end(), to) != reqs.end()) return false;

    reqs.push_back(to);
    required_by_[to].push_back(from);
    return true;
}

bool DepGraph::has_node(const std::string& name) const {
    return (requires_.count(name) > 0);
}

std::size_t DepGraph::node_count() const noexcept {
    return requires_.size();
}

const std::vector<std::string>& DepGraph::requirements(const std::string& name) const {
    // TODO: return the stored list; for an unknown name return a reference
    // to an empty vector that outlives the call (e.g. a function-local
    // static const).
    static const std::vector<std::string> empty;
    auto iter = requires_.find(name);

    if (iter == requires_.end()) return empty;
    else return iter->second;
}

bool DepGraph::order_from(const std::string& root, std::vector<std::string>* out,
                          std::string* error) const {
    // TODO: DFS with three colors (white / gray = on the current path /
    // black = finished). Spec §6.2 gives the exact error strings, and
    // Appendix D traces the diamond.
    // Clues:
    //  * Keep a vector<string> path of the gray nodes: push_back when a node
    //    turns gray, pop_back when it turns black. When an edge reaches a
    //    gray node x, the cycle is the part of path from x to the end, then
    //    x again. Check yourself with a>b, a>c, c>a: the answer is
    //    "cycle: a -> c -> a" (b is already finished and must not appear).
    //  * Append a node to *out when it turns BLACK (after its requirements),
    //    never when it turns gray.
    //  * Order of checks for each edge: missing node, then gray (cycle),
    //    then white (visit). Black: skip, that is not a cycle.
    //  * Separators are exactly " -> " (space, dash, greater-than, space).

    enum Color { White, Gray, Black };

    if (!has_node(root)) {
        *error = "unknown: " + root;
         return false;
    }

    out->clear();

    std::unordered_map<std::string, Color> color;
    std::vector<std::string> path;
    std::vector<std::size_t> next;

    path.push_back(root);
    next.push_back(0);
    color[root] = Color::Gray;

    // x and y naming convention matches spec error text
    while (!path.empty()) {
        const std::string y = path.back();
        const std::vector<std::string>& reqmnts = requirements(y);

        if (next.back() == reqmnts.size()) {
            color[y] = Color::Black;
            out->push_back(y);
            path.pop_back();
            next.pop_back();
        }
        else {
            const std::string x = reqmnts[next.back()];
            next.back()++;
            if (!has_node(x)) {
                *error = "missing: " + x + " (required by " + y + ")";
                return false;
            }
            if (color[x] == Color::Gray) {
                // Generate cycle error text
                std::string cycle_err_txt = "cycle: ";
                auto it = std::find(path.begin(), path.end(), x);
                while (it != path.end()) {
                    cycle_err_txt += *it + " -> ";
                    it++;
                }
                cycle_err_txt += x;

                *error = cycle_err_txt;
                return false;
            }
            if (color[x] == Color::White) {
                color[x] = Color::Gray;
                path.push_back(x);
                next.push_back(0);
            }
        }
    } // while (!path.empty)) {...}

    return true;
}

std::vector<std::string> DepGraph::dependents(const std::string& name) const {
    // TODO: BFS over the reversed edges.
    // Clues:
    //  * Mark `name` itself as seen before you start, so a cycle can't add
    //    it to the result.
    //  * The order is by (distance, name). Easiest: sort each BFS level
    //    alphabetically before appending it. Sorting the whole result by
    //    name alone loses the nearest-first order.
    //  * std::queue<std::pair<std::string, int>> (node, distance) works, or
    //    process one level (a vector) at a time.

    std::vector<std::string> seen;
    std::vector<std::string> result;
    std::vector<std::string> level;

    seen.push_back(name);
    level.push_back(name);

    while (!level.empty()) {
        std::vector<std::string> next;

        for (auto& node : level) {
            auto iterator = required_by_.find(node);
            if (iterator != required_by_.end()) {
                for (auto& req : iterator->second) {
                    if (std::find(seen.begin(), seen.end(), req) == seen.end()) {
                        seen.push_back(req);
                        next.push_back(req);
                    }
                }
            }
        }

        std::sort(next.begin(), next.end()); // ensures alphabetical order
        result.insert(result.end(), next.begin(), next.end());
        level = std::move(next);
    }
    return result;
}
