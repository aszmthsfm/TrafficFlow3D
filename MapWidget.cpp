#include "MapWidget.h"
#include <QMouseEvent>
#include <QWheelEvent>
#include <QMatrix4x4>
#include <QVector3D>
#include <algorithm>
#include <cmath>

#pragma comment(lib, "opengl32.lib")

MapWidget::MapWidget(QWidget* parent)
    : QOpenGLWidget(parent)
{
    setFocusPolicy(Qt::StrongFocus);
}

MapWidget::~MapWidget() {
    makeCurrent();
    m_renderer.cleanup();
    doneCurrent();
}

static float checkVehicleIntersection(const Ray& ray, const Vehicle& veh) {
    const float len = veh.length;
    const float halfW = veh.width / 2.0f;
    const float h = (veh.length > 6.0f) ? 3.0f : 1.7f;

    QMatrix4x4 toLocal;
    toLocal.rotate(veh.angle, 0.0f, 0.0f, 1.0f);
    toLocal.translate(-veh.x, -veh.y, -0.1f);
    QVector3D rayOriginLocal = toLocal.map(ray.origin);
    QVector3D rayDirLocal = toLocal.mapVector(ray.direction);

    QVector3D boxMin(-halfW, -len, 0.0f);
    QVector3D boxMax(halfW, 0.0f, h);

    float tMin = 0.0f;
    float tMax = 1e6f;

    auto testSlab = [&](float origin, float dir, float minB, float maxB) -> bool {
        if (std::abs(dir) < 1e-6f) {
            return (origin >= minB && origin <= maxB);
        }
        float t1 = (minB - origin) / dir;
        float t2 = (maxB - origin) / dir;
        if (t1 > t2) std::swap(t1, t2);
        tMin = std::max(tMin, t1);
        tMax = std::min(tMax, t2);
        return tMin <= tMax;
        };

    if (!testSlab(rayOriginLocal.x(), rayDirLocal.x(), boxMin.x(), boxMax.x())) return -1.0f;
    if (!testSlab(rayOriginLocal.y(), rayDirLocal.y(), boxMin.y(), boxMax.y())) return -1.0f;
    if (!testSlab(rayOriginLocal.z(), rayDirLocal.z(), boxMin.z(), boxMax.z())) return -1.0f;

    return tMin;
}

void MapWidget::setRotation(float angle) {
    m_camera.setRotation(angle);
    update();
}

void MapWidget::setFocus(float x, float y, float zoomVal) {
    m_camera.setFocus(x, y, zoomVal);
    update();
}

void MapWidget::set3D(bool enable) {
    m_camera.set3D(enable);
    update();
}

void MapWidget::setData(std::shared_ptr<MapData> data) {
    m_data = data;
    fitMap();
}

void MapWidget::fitMap() {
    if (!m_data) return;
    QRectF bounds = m_data->bounds();
    float w = static_cast<float>(bounds.width());
    float h = static_cast<float>(bounds.height());
    if (w > 0.0f && h > 0.0f) {
        float viewW = (width() > 50) ? static_cast<float>(width()) : 600.0f;
        float viewH = (height() > 50) ? static_cast<float>(height()) : 600.0f;
        float scale = std::min(viewW / w, viewH / h) * 0.9f;
        m_camera.setFocus(static_cast<float>(bounds.center().x()),
            static_cast<float>(bounds.center().y()),
            scale);
    }
    update();
}

void MapWidget::initializeGL() {
    initializeOpenGLFunctions();
    m_renderer.initialize(m_config, m_style == STYLE_REALISTIC);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_NORMALIZE);

    // 配置主方向光（由 MapRenderer 仅在 3D 车辆绘制阶段动态开启）
    glEnable(GL_LIGHT0);
    GLfloat lightAmbient[] = { 0.55f, 0.55f, 0.55f, 1.0f };
    GLfloat lightDiffuse[] = { 0.95f, 0.95f, 0.95f, 1.0f };
    GLfloat lightPos[] = { 0.4f, -0.5f, 1.0f, 0.0f };
    glLightfv(GL_LIGHT0, GL_AMBIENT, lightAmbient);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, lightDiffuse);
    glLightfv(GL_LIGHT0, GL_POSITION, lightPos);

    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
}

void MapWidget::resizeGL(int w, int h) {
    const qreal dpr = devicePixelRatioF();
    glViewport(0, 0, static_cast<int>(w * dpr), static_cast<int>(h * dpr));
    m_camera.setViewport(std::max(1, w), std::max(1, h));
}

void MapWidget::paintGL() {
    QColor bg = m_config.map.backgroundColor;
    if (m_style == STYLE_REALISTIC) {
        glClearColor(0.11f, 0.27f, 0.16f, 1.0f);
    }
    else {
        glClearColor(bg.redF(), bg.greenF(), bg.blueF(), 1.0f);
    }
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    if (!m_data) return;

    m_camera.applyProjection();
    m_camera.applyModelView();
    m_renderer.render(m_data, m_config, m_camera.is3D(), static_cast<int>(m_style));
}

void MapWidget::mousePressEvent(QMouseEvent* event) {
    m_lastMousePos = event->pos();
    m_pressPos = event->pos();
}

void MapWidget::mouseMoveEvent(QMouseEvent* event) {
    QPoint delta = event->pos() - m_lastMousePos;
    m_lastMousePos = event->pos();

    if (event->buttons() & Qt::LeftButton) {
        m_camera.pan(delta);
        update();
    }
    else if (event->buttons() & Qt::RightButton) {
        m_camera.rotate(delta);
        update();
    }
}

void MapWidget::mouseReleaseEvent(QMouseEvent* event) {
    QPoint dist = event->pos() - m_pressPos;
    int moveDist = std::abs(dist.x()) + std::abs(dist.y());

    if (moveDist < 5 && event->button() == Qt::LeftButton && m_data) {
        Ray pickRay = m_camera.getRay(event->pos());

        float minDistance = 1e6f;
        QString selectedId;

        for (const auto& veh : m_data->vehicles()) {
            float hitDist = checkVehicleIntersection(pickRay, veh);
            if (hitDist > 0.0f && hitDist < minDistance) {
                minDistance = hitDist;
                selectedId = veh.id;
            }
        }

        m_data->setSelectedVehicleId(selectedId);
        emit selectionChanged();
        update();
    }
}

void MapWidget::wheelEvent(QWheelEvent* event) {
    m_camera.zoom(event->angleDelta().y());
    update();
}

void MapWidget::onResetView() {
    m_camera.resetCameraAngles();
    fitMap();
    update();
}