#include <SFML/Graphics.hpp>
#include <iostream>
#include <vector>
#include <queue>
#include <cmath>
#include <climits>

using namespace std;

/* ================= DATA STRUCTURES ================= */

struct Edge {
    int from, to;
    int cap, flow;
    int rev;            // index of reverse edge
    bool real;           // true = original edge
};

vector<Edge> edges;
vector<vector<int>> adj;
vector<sf::Vector2f> pos;

vector<vector<int>> allPaths;   // stores ALL augmenting paths
vector<int> lastPath;           // current path
bool finished = false;

const int INF = 1e9;

/* ================= ADD EDGE ================= */

void addEdge(int u, int v, int cap, bool real) {
    Edge a = {u, v, cap, 0, (int)edges.size() + 1, real};
    Edge b = {v, u, 0,   0, (int)edges.size(), false};
    edges.push_back(a);
    edges.push_back(b);
    adj[u].push_back(edges.size() - 2);
    adj[v].push_back(edges.size() - 1);
}

/* Convert undirected edge to flow network */
void convertUndirected(int u, int v, int w) {
    addEdge(u, v, w, true);
    addEdge(v, u, w, true);
}

/* ================= BFS ================= */

bool bfs(int s, int t, vector<int>& parent) {
    fill(parent.begin(), parent.end(), -1);
    queue<int> q;
    q.push(s);
    parent[s] = -2;

    while (!q.empty()) {
        int u = q.front(); q.pop();
        for (int id : adj[u]) {
            Edge &e = edges[id];
            if (parent[e.to] == -1 && e.cap - e.flow > 0) {
                parent[e.to] = id;
                if (e.to == t) return true;
                q.push(e.to);
            }
        }
    }
    return false;
}

/* ================= ONE AUGMENTATION STEP ================= */

bool fordFulkersonStep(int s, int t, int &maxFlow) {
    vector<int> parent(adj.size());
    if (!bfs(s, t, parent)) {
        finished = true;
        return false;
    }

    lastPath.clear();
    int flow = INF;

    for (int v = t; v != s; v = edges[parent[v]].from)
        flow = min(flow, edges[parent[v]].cap - edges[parent[v]].flow);

    for (int v = t; v != s; v = edges[parent[v]].from) {
        int id = parent[v];
        edges[id].flow += flow;
        edges[edges[id].rev].flow -= flow;
        lastPath.push_back(id);
    }

    allPaths.push_back(lastPath);
    maxFlow += flow;
    return true;
}

/* ================= MAIN ================= */

int main() {

    /* -------- TERMINAL INPUT -------- */
    int n, m;
    cout << "Enter number of nodes: ";
    cin >> n;

    cout << "Enter number of edges: ";
    cin >> m;

    adj.resize(n);

    cout << "Enter undirected edges (u v capacity):\n";
    for (int i = 0; i < m; i++) {
        int u, v, w;
        cin >> u >> v >> w;
        convertUndirected(u, v, w);
    }

    int s, t;
    cout << "Enter source: ";
    cin >> s;
    cout << "Enter sink: ";
    cin >> t;

    /* -------- NODE POSITIONS -------- */
    pos.resize(n);
    float cx = 600, cy = 400, r = 260;
    for (int i = 0; i < n; i++) {
        float ang = 2 * M_PI * i / n;
        pos[i] = {cx + r * cos(ang), cy + r * sin(ang)};
    }

    /* -------- WINDOW -------- */
    sf::RenderWindow window(
        sf::VideoMode(1200, 800),
        "Ford–Fulkerson | SPACE = next step"
    );

    sf::Font font;
    font.loadFromFile("/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf");
    font.setSmooth(false);

    int maxFlow = 0;

    /* ================= GUI LOOP ================= */

    while (window.isOpen()) {
        sf::Event event;
        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed)
                window.close();

            if (event.type == sf::Event::KeyPressed &&
                event.key.code == sf::Keyboard::Space) {
                fordFulkersonStep(s, t, maxFlow);
            }
        }

        window.clear(sf::Color::Black);

        /* -------- DRAW EDGES -------- */
        for (int i = 0; i < edges.size(); i++) {
            Edge &e = edges[i];
            if (!e.real) continue;

            sf::Color color(180,180,180);

            // last path = RED
            for (int id : lastPath)
                if (id == i)
                    color = sf::Color::Red;

            // final max paths = YELLOW
            if (finished) {
                for (auto &p : allPaths)
                    for (int id : p)
                        if (id == i)
                            color = sf::Color::Yellow;
            }

            sf::Vertex line[] = {
                sf::Vertex(pos[e.from], color),
                sf::Vertex(pos[e.to], color)
            };
            window.draw(line, 2, sf::Lines);

            sf::Vector2f mid = (pos[e.from] + pos[e.to]) / 2.f;
            sf::Vector2f dir = pos[e.to] - pos[e.from];
            float len = sqrt(dir.x*dir.x + dir.y*dir.y);
            sf::Vector2f perp(-dir.y/len, dir.x/len);

            sf::Text txt;
            txt.setFont(font);
            txt.setCharacterSize(18);
            txt.setFillColor(sf::Color::Cyan);
            txt.setString(to_string(e.flow) + "/" + to_string(e.cap));
            txt.setPosition(mid + perp * 14.f);
            window.draw(txt);
        }

        /* -------- DRAW NODES -------- */
        for (int i = 0; i < n; i++) {
            sf::CircleShape node(24);
            node.setOrigin(24,24);
            node.setPosition(pos[i]);

            if (i == s) node.setFillColor(sf::Color::Blue);
            else if (i == t) node.setFillColor(sf::Color::Red);
            else node.setFillColor(sf::Color(140,140,140));

            window.draw(node);

            sf::Text id;
            id.setFont(font);
            id.setCharacterSize(18);
            id.setFillColor(sf::Color::White);
            id.setString(to_string(i));
            id.setPosition(pos[i].x - 6, pos[i].y - 12);
            window.draw(id);
        }

        /* -------- INFO -------- */
        sf::Text mf("Max Flow = " + to_string(maxFlow), font, 26);
        mf.setFillColor(sf::Color::Green);
        mf.setPosition(20,20);
        window.draw(mf);

        if (finished) {
            sf::Text done("Max Flow Achieved\nAll paths shown in YELLOW",
                          font, 18);
            done.setFillColor(sf::Color::Yellow);
            done.setPosition(20, 70);
            window.draw(done);
        } else {
            sf::Text hint("Press SPACE for next augmentation", font, 18);
            hint.setPosition(20, 70);
            window.draw(hint);
        }

        window.display();
    }

    return 0;
}
