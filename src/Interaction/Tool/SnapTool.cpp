#include "SnapTool.hpp"
#include <V3d_View.hxx>
#include <AIS_InteractiveContext.hxx>
#include <QDebug>

SnapTool::SnapTool(QObject* parent)
    : QObject(parent), m_snapRadiusPx(8), m_view(nullptr), m_ctx(nullptr) {}

void SnapTool::setEnabledSnaps(const std::vector<SnapType>& types) {
    m_enabledTypes = types;
}

void SnapTool::setSnapRadiusPixels(int radius) {
    m_snapRadiusPx = radius;
}

void SnapTool::setViewContext(V3d_View* view, AIS_InteractiveContext* ctx) {
    m_view = view;
    m_ctx = ctx;
}

void SnapTool::setCandidates(const std::vector<SnapCandidate>& candidates) {
    m_candidates = candidates;
}

SnapResult SnapTool::snap(int mouseX_px, int mouseY_px) {
    SnapResult res;
    res.found = false;

    if (!m_view) return res;

    gp_Pnt2d mouseWorld = screenToWorld(mouseX_px, mouseY_px);

    // 优先端点检测
    for (const auto& c : m_candidates) {
        for (const auto& pt : c.endpoints) {
            double dx = pt.X() - mouseWorld.X();
            double dy = pt.Y() - mouseWorld.Y();
            double dist = std::sqrt(dx*dx + dy*dy);
            if (dist <= pixelsToWorldDistance(m_snapRadiusPx)) {
                res.found = true;
                res.point = pt;
                res.hint = "端点";
                res.type = SnapType::Endpoint;
                return res;
            }
        }
    }

    // 近邻检测（简单示例）
    for (const auto& c : m_candidates) {
        gp_Pnt2d p = c.center;
        double dx = p.X() - mouseWorld.X();
        double dy = p.Y() - mouseWorld.Y();
        double dist = std::sqrt(dx*dx + dy*dy);
        if (dist <= pixelsToWorldDistance(m_snapRadiusPx)) {
            res.found = true;
            res.point = p;
            res.hint = "圆心";
            res.type = SnapType::Center;
            return res;
        }
    }

    return res;
}

gp_Pnt2d SnapTool::screenToWorld(int x_px, int y_px) {
    double dpr = 1.0; // assume devicePixelRatio handled by caller
    // Convert screen px to view projection coords
    double x, y, z;
    m_view->Convert(x_px, y_px, x, y, z);
    return gp_Pnt2d(x, y);
}

double SnapTool::pixelsToWorldDistance(double pxDist) {
    // approximate by projecting pixel offset to world distance at screen center
    // This is a simple heuristic; refine if needed
    if (!m_view) return pxDist * 0.001;
    double x0, y0, z0;
    m_view->Convert(0, 0, x0, y0, z0);
    double x1, y1, z1;
    m_view->Convert(pxDist, 0, x1, y1, z1);
    double dx = x1 - x0;
    double dy = y1 - y0;
    return std::sqrt(dx*dx + dy*dy);
}
