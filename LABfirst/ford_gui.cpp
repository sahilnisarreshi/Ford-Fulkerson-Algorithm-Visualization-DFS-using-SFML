#include <SFML/Graphics.hpp>
#include <iostream>
#include <vector>
#include <cmath>
#include <map>

using namespace std;

static const int INF = 1e9;//very large number (finds min residual capacity)
static const float LABEL_OFFSET = 26.f; //how far edge labels are shifted so they don’t overlap edges

struct FlowEdge {
    int u, v;
    int capacity;
    int used;// how much capacity used
};

vector<FlowEdge> network; //list of all edges
vector<vector<int>> graph;
vector<sf::Vector2f> nodePos; //for drawing positions of nodes on screen
vector<int> currentPath;   // stores edge IDs of current augmenting path

//Graph implementation 

void addDirected(int u, int v, int cap) {
    network.push_back({u, v, cap, 0});
    network.push_back({v, u, 0, 0}); // residual
    graph[u].push_back(network.size() - 2);//forward edge
    graph[v].push_back(network.size() - 1);//backward edge
}

void addUndirected(int u, int v, int cap) {
    addDirected(u, v, cap);
    addDirected(v, u, cap);
}

// FORD FULKERSON (DFS) 

int dfs(int u, int t, int pushed, vector<bool>& vis) { //how much flow we can still push on this path
    if (u == t) return pushed;
    vis[u] = true;

    for (int id : graph[u]) {
        FlowEdge &e = network[id]; // edges refrence 
        if (!vis[e.v] && e.capacity - e.used > 0) { // not visited and capacity not fully used
            int flow = dfs(e.v, t, min(pushed, e.capacity - e.used),vis);
            if (flow > 0) { //if not then dead end, try another edge
                network[id].used += flow; //Increases flow on the current edge
                network[id ^ 1].used -= flow; // if we want to go grom v to u
                currentPath.push_back(id);   // record path edge
                return flow;
            }
        }
    }
    return 0;
}

bool runOneAugmentation(int s, int t, int &totalFlow) { // returns augmented path 
    currentPath.clear();
    vector<bool> vis (graph.size(), false);

    int pushed = dfs(s, t, INF, vis);
    if (pushed == 0) return false; //no path exists (if>0 then exists)

    totalFlow += pushed;
    return true;
}
//whether a given edge (id) is part of the current augmenting path.
bool isPathEdge(int id) {
    for (int x : currentPath)
        if (x == id) return true;
    return false;
}

sf::Color edgeLabelColor(const FlowEdge& e) {
    if (e.used == 0) return sf::Color::Blue; //Edge is unused
    if (e.used == e.capacity) return sf::Color::Red; //edge is fully used
    return sf::Color(138, 43, 226); // edge is not fully used
}

void drawArrow(sf::RenderWindow& win,
               sf::Vector2f a,
               sf::Vector2f b,
               sf::Color col) {

    sf::Vertex line[] = {
        sf::Vertex(a, col),
        sf::Vertex(b, col)
    };
    win.draw(line, 2, sf::Lines);

    sf::Vector2f d = b - a;
    float len = sqrt(d.x*d.x + d.y*d.y);
    if (len == 0) return;
    d /= len;

    sf::Vector2f perp(-d.y, d.x);
    sf::Vector2f tip = a + d * (len * 0.88f);

    sf::Vertex arrow[] = {
        sf::Vertex(tip, col),
        sf::Vertex(tip - d*10.f + perp*5.f, col),
        sf::Vertex(tip - d*10.f - perp*5.f, col),
        sf::Vertex(tip, col)
    };
    win.draw(arrow, 4, sf::LineStrip);
}


int main() {
    int n, m;
    cout << "Nodes: ";
    cin >> n;
    cout << "Edges: ";
    cin >> m;

    graph.assign(n, {});

    cout << "Enter edges (u v cap):\n";
    for (int i = 0; i < m; i++) {
        int u, v, c;
        cin >> u >> v >> c;
        addUndirected(u, v, c);
    }

    int source, sink;
    cout << "Source: "; cin >> source;
    cout << "Sink: ";   cin >> sink;

    nodePos.resize(n);
    float cx = 460, cy = 320, rad = 230;
    for (int i = 0; i < n; i++) {
        float ang = 2 * M_PI * i / n;
        nodePos[i] = {cx + rad*cos(ang), cy + rad*sin(ang)};
    }

    sf::RenderWindow window(
        sf::VideoMode(920, 640),
        "Ford–Fulkerson (DFS) – Green Augmenting Path"
    );
    window.setFramerateLimit(60);

    sf::Font font;
    font.loadFromFile("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf");

    int maxFlow = 0;

    while (window.isOpen()) {
        sf::Event ev;
        while (window.pollEvent(ev)) {
            if (ev.type == sf::Event::Closed)
                window.close();

            if (ev.type == sf::Event::KeyPressed) {
                if (ev.key.code == sf::Keyboard::Space)
                    runOneAugmentation(source, sink, maxFlow);

                if (ev.key.code == sf::Keyboard::R) {
                    for (auto &e : network) e.used = 0;
                    currentPath.clear();
                    maxFlow = 0;
                }
            }
        }

        window.clear(sf::Color(25,25,25));

        map<pair<int,int>, bool> done;
        for (int i = 0; i < (int)network.size(); i++) {
            auto &e = network[i];
            if (e.capacity == 0) continue;
            if (done[{e.u, e.v}]) continue;
            done[{e.u, e.v}] = true;

            // GREEN if part of augmenting path
            sf::Color lineColor = isPathEdge(i)
                                  ? sf::Color::Green
                                  : sf::Color::White;

            drawArrow(window, nodePos[e.u], nodePos[e.v], lineColor);

            sf::Vector2f mid = (nodePos[e.u] + nodePos[e.v]) / 2.f;
            sf::Vector2f dir = nodePos[e.v] - nodePos[e.u];
            float len = sqrt(dir.x*dir.x + dir.y*dir.y);
            if (len == 0) continue;
            dir /= len;
            sf::Vector2f perp(-dir.y, dir.x);
            mid += perp * LABEL_OFFSET;

            sf::Text txt;
            txt.setFont(font);
            txt.setCharacterSize(14);
            txt.setFillColor(edgeLabelColor(e));
            txt.setString(to_string(e.used) + "/" + to_string(e.capacity));

            auto b = txt.getLocalBounds();
            txt.setOrigin(b.width/2, b.height/2);
            txt.setPosition(mid);
            window.draw(txt);
        }

        for (int i = 0; i < n; i++) {
            sf::CircleShape node(24);
            node.setOrigin(24,24);
            node.setPosition(nodePos[i]);

            if (i == source) node.setFillColor(sf::Color::Blue);
            else if (i == sink) node.setFillColor(sf::Color::Red);
            else node.setFillColor(sf::Color(120,120,120));

            window.draw(node);

            sf::Text id;
            id.setFont(font);
            id.setCharacterSize(18);
            id.setFillColor(sf::Color::White);
            id.setString(to_string(i));

            auto bb = id.getLocalBounds();
            id.setOrigin(bb.width/2, bb.height/2);
            id.setPosition(nodePos[i]);
            window.draw(id);
        }

        sf::Text info("Max Flow = " + to_string(maxFlow), font, 20);
        info.setPosition(20,20);
        info.setFillColor(sf::Color::Cyan);
        window.draw(info);

        window.display();
    }

    return 0;
}
