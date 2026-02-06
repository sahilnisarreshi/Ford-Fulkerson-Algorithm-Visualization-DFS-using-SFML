#include <SFML/Graphics.hpp>
#include <iostream>
#include <vector>
#include <queue>
#include <cmath>
#include <map>

using namespace std;

static const int INF = 1e9; //very large number (finds min residual capacity)
static const float LABEL_OFFSET = 26.f; //how far edge labels are shifted so they don’t overlap edges

struct FlowEdge {
    int u, v;
    int capacity;
    int used; // how much capacity used
};
 
vector<FlowEdge> network; //list of all edges
vector<vector<int>> graph;
vector<sf::Vector2f> nodePos;//for drawing positions of nodes on screen

//Graph
void addDirected(int u, int v, int cap) { // edge with capacity
    network.push_back({u, v, cap, 0});
    network.push_back({v, u, 0, 0});      // residual/virtual edge
    graph[u].push_back(network.size() - 2); //forward edge
    graph[v].push_back(network.size() - 1); //backward edge
}

void addUndirected(int u, int v, int cap) {
    addDirected(u, v, cap);
    addDirected(v, u, cap);
}

// Max flow (EDMONDS–KARP)
bool bfsPath(int s, int t, vector<int>& parent) {
    fill(parent.begin(), parent.end(), -1); //mark all nodes unvisited
    queue<int> q;
    q.push(s);
    parent[s] = -2; // no parent initially

    while (!q.empty()) {
        int cur = q.front(); q.pop();
        for (int id : graph[cur]) {
            FlowEdge &e = network[id]; //edge refrence
            if (parent[e.v] == -1 && e.capacity - e.used > 0) {
                parent[e.v] = id;
                if (e.v == t) return true;
                q.push(e.v);
            }
        }
    }
    return false;
}

bool runOneAugmentation(int s, int t, int &totalFlow) {
    vector<int> parent(graph.size());
    if (!bfsPath(s, t, parent)) return false; // if no path algo stops

    int pushed = INF;
    for (int v = t; v != s; v = network[parent[v]].u) // goes to previous vertex
        pushed = min(pushed, network[parent[v]].capacity - network[parent[v]].used);

    for (int v = t; v != s; v = network[parent[v]].u) {  
        network[parent[v] ^ 1].used -= pushed; // 4^1=5 so 5^1=4  
        //Allow pushed units of flow to be sent BACK in the future if we wnat to go in reverse direction flow for that will be used - pushed
    }

    totalFlow += pushed;
    return true;
}
// edge coloring
sf::Color edgeColor(const FlowEdge& e) {
    if (e.used == 0) return sf::Color::blue; //unused
    if (e.used == e.capacity) return sf::Color::Red;//fully used
    return sf::Color::violet; // partially
}

void drawArrow(sf::RenderWindow& win, sf::Vector2f a, sf::Vector2f b) {
    sf::Vertex line[] = {
        sf::Vertex(a, sf::Color::White),
        sf::Vertex(b, sf::Color::White) // draws white line from a to b
    };
    win.draw(line, 2, sf::Lines);

    sf::Vector2f d = b - a;
    float len = sqrt(d.x*d.x + d.y*d.y); // distance between a and b
    if (len == 0) return;
    d /= len; // d = unit vector

    sf::Vector2f perp(-d.y, d.x); // This gives a vector 90° sideways to the edge Used to spread the arrow head left and right.
    sf::Vector2f tip = a + d * (len * 0.88f);// moves a->b stops at 88% len

    sf::Vertex arrow[] = {
        sf::Vertex(tip),
        sf::Vertex(tip - d*10.f + perp*5.f), //d*10 -> arrow len
        sf::Vertex(tip - d*10.f - perp*5.f), //perp*5 → arrow width
        sf::Vertex(tip)
    };
    win.draw(arrow, 4, sf::LineStrip); //LineStrip connects all points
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

    /* Node layout */
    nodePos.resize(n);
    float cx = 460, cy = 320, rad = 230;
    for (int i = 0; i < n; i++) {
        float ang = 2 * M_PI * i / n;
        nodePos[i] = {cx + rad*cos(ang), cy + rad*sin(ang)};
    }

    sf::RenderWindow window(
        sf::VideoMode(920, 640),
        "Ford–Fulkerson Visualization"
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
                    maxFlow = 0;
                }
            }
        }

        window.clear(sf::Color(25,25,25));

        /* Draw edges */
        map<pair<int,int>, bool> done;
        for (auto &e : network) {
            if (e.capacity == 0) continue;
            if (done[{e.u,e.v}]) continue;
            done[{e.u,e.v}] = true;

            drawArrow(window, nodePos[e.u], nodePos[e.v]);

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
            txt.setFillColor(edgeColor(e));
            txt.setString(to_string(e.used) + "/" + to_string(e.capacity));

            auto b = txt.getLocalBounds();
            txt.setOrigin(b.width/2, b.height/2);
            txt.setPosition(mid);

            window.draw(txt);
        }

        /* Draw nodes */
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

        /* Info */
        sf::Text info("Max Flow = " + to_string(maxFlow), font, 20);
        info.setPosition(20,20);
        info.setFillColor(sf::Color::Cyan);
        window.draw(info);

        window.display();
    }

    return 0;
}
