#include "raylib.h"
#include <vector>
#include <queue>
#include <algorithm>
#include <limits>
#include <cmath>

using namespace std;

/* ================= COLORS ================= */
const Color BG_COLOR      = {241,243,244,255};
const Color ROAD_COLOR    = {200,200,200,255};
const Color BEST_BLUE     = {66,133,244,255};
const Color ALT_GRAY      = {160,160,160,255};

const Color SELLER_CLR    = {52,168,83,255};
const Color DELIVERY_CLR  = {234,67,53,255};

const Color TRAFFIC_MED   = {251,188,5,255};
const Color TRAFFIC_HEAVY = {234,67,53,255};

/* ================= DATA ================= */
struct Node {
    Vector2 pos;
    Color color;
};

struct Edge {
    int to;
    float km;
    float speed;
    float traffic;
};

struct Route {
    vector<int> path;
    float km = 0;
    float min = 0;
};

/* ================= GLOBAL ================= */
vector<Node> nodes;
vector<vector<Edge>> graph;
bool raining = false;

/* ================= ROUTING ================= */
Route Dijkstra(int s, int e, const vector<vector<Edge>>& g) {
    int n = g.size();
    vector<float> dist(n, 1e9f);
    vector<int> parent(n, -1);

    priority_queue<pair<float,int>, vector<pair<float,int>>, greater<>> pq;
    pq.push({0,s});
    dist[s] = 0;

    while(!pq.empty()) {
        auto [d,u] = pq.top(); pq.pop();
        if(d > dist[u]) continue;

        for(auto &ed : g[u]) {
            float weather = raining ? 1.3f : 1.0f;
            float cost = (ed.km / ed.speed) * 60.0f * ed.traffic * weather;
            if(dist[u] + cost < dist[ed.to]) {
                dist[ed.to] = dist[u] + cost;
                parent[ed.to] = u;
                pq.push({dist[ed.to], ed.to});
            }
        }
    }

    Route r;
    for(int v=e; v!=-1; v=parent[v]) r.path.push_back(v);
    reverse(r.path.begin(), r.path.end());

    for(int i=0;i+1<r.path.size();i++) {
        for(auto &ed : g[r.path[i]]) {
            if(ed.to == r.path[i+1]) {
                float weather = raining ? 1.3f : 1.0f;
                r.km  += ed.km;
                r.min += (ed.km / ed.speed) * 60.0f * ed.traffic * weather;
            }
        }
    }
    return r;
}

/* ================= MAP ================= */
void BuildMap() {
    nodes = {
        {{120,420}, SELLER_CLR},
        {{300,240}, BEST_BLUE},
        {{300,600}, BEST_BLUE},
        {{520,420}, BEST_BLUE},
        {{720,240}, BEST_BLUE},
        {{720,600}, BEST_BLUE},
        {{920,420}, DELIVERY_CLR}
    };

    graph.assign(nodes.size(), {});
    auto add=[&](int a,int b,float km,float sp,float t){
        graph[a].push_back({b,km,sp,t});
        graph[b].push_back({a,km,sp,t});
    };

    add(0,1,3,60,1.0);
    add(1,4,4,60,1.4);
    add(4,6,3,55,1.0);

    add(0,2,4,45,2.0);
    add(2,5,4,50,1.4);
    add(5,6,3,50,1.0);

    add(1,3,2,50,1.0);
    add(3,4,2,45,1.4);
    add(3,5,2,40,2.0);
}

/* ================= DRAW HELPERS ================= */
Vector2 OffsetPoint(Vector2 a, Vector2 b, float offset) {
    Vector2 dir = { b.y - a.y, -(b.x - a.x) };
    float len = sqrtf(dir.x*dir.x + dir.y*dir.y);
    if(len != 0) {
        dir.x /= len;
        dir.y /= len;
    }
    return { a.x + dir.x * offset, a.y + dir.y * offset };
}

void DrawRoute(const Route& r, float offset, Color c, bool traffic) {
    for(int i=0;i+1<r.path.size();i++) {
        Vector2 a = nodes[r.path[i]].pos;
        Vector2 b = nodes[r.path[i+1]].pos;

        Vector2 oa = OffsetPoint(a,b,offset);
        Vector2 ob = OffsetPoint(b,a,offset);

        DrawLineBezier(oa,ob,5,c);

        if(traffic) {
            for(auto &e : graph[r.path[i]])
                if(e.to == r.path[i+1] && e.traffic > 1.2f) {
                    Color tc = e.traffic < 1.8f ? TRAFFIC_MED : TRAFFIC_HEAVY;
                    DrawLineBezier(oa,ob,9,tc);
                }
        }
    }
}

void DrawRouteLabel(const Route& r, float offset) {
    int i = r.path.size()/2;
    Vector2 a = nodes[r.path[i]].pos;
    Vector2 b = nodes[r.path[i+1]].pos;

    Vector2 p = OffsetPoint(
        {(a.x+b.x)/2,(a.y+b.y)/2},
        {(a.x+b.x)/2,(a.y+b.y)/2},
        offset
    );

    const char* txt = TextFormat("%.1f km • %.1f min", r.km, r.min);
    Vector2 sz = MeasureTextEx(GetFontDefault(),txt,14,1);

    DrawRectangle(p.x - sz.x/2 - 6, p.y - sz.y/2 - 4,
                  sz.x + 12, sz.y + 8, Fade(WHITE,0.95f));
    DrawRectangleLines(p.x - sz.x/2 - 6, p.y - sz.y/2 - 4,
                       sz.x + 12, sz.y + 8, LIGHTGRAY);
    DrawText(txt,p.x - sz.x/2,p.y - sz.y/2,14,DARKGRAY);
}

/* ================= MAIN ================= */
int main() {
    InitWindow(1400,900,"Google Maps Style Logistics Routing");
    SetTargetFPS(60);

    BuildMap();

    while(!WindowShouldClose()) {
        if(IsKeyPressed(KEY_R)) raining = !raining;

        Route best = Dijkstra(0,6,graph);
        vector<Route> routes = {best};

        for(int k=1;k<best.path.size()-1 && routes.size()<5;k++) {
            auto g2 = graph;
            int a=best.path[k], b=best.path[k+1];
            g2[a].erase(remove_if(g2[a].begin(),g2[a].end(),[&](Edge&e){return e.to==b;}),g2[a].end());
            g2[b].erase(remove_if(g2[b].begin(),g2[b].end(),[&](Edge&e){return e.to==a;}),g2[b].end());
            Route r = Dijkstra(0,6,g2);
            if(!r.path.empty()) routes.push_back(r);
        }

        BeginDrawing();
        ClearBackground(BG_COLOR);

        for(int i=0;i<graph.size();i++)
            for(auto&e:graph[i])
                if(i<e.to)
                    DrawLineBezier(nodes[i].pos,nodes[e.to].pos,3,ROAD_COLOR);

        float offsets[] = {-40,-20,0,20,40};

        for(int i=routes.size()-1;i>=1;i--) {
            DrawRoute(routes[i], offsets[i], ALT_GRAY, false);
            DrawRouteLabel(routes[i], offsets[i]);
        }

        DrawRoute(routes[0], offsets[0], BEST_BLUE, true);
        DrawRouteLabel(routes[0], offsets[0]);

        for(auto &n:nodes) {
            DrawCircleV(n.pos,12,n.color);
            DrawCircleLinesV(n.pos,12,DARKGRAY);
        }

        DrawText(raining ? "RAIN: ON" : "RAIN: OFF", 20, 20, 16, raining ? RED : DARKGRAY);

        EndDrawing();
    }

    CloseWindow();
    return 0;
}
