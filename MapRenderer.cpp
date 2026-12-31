#include "MapRenderer.h"
#include "ConfigLoader.h"
#include <QDebug>
#include <QFile>
#include <QImage>
#include <QTextStream>
#include <QVector2D>
#include <QVector3D>
#include <algorithm>
#include <cmath>
#include <limits>
#include <GL/gl.h>

MapRenderer::MapRenderer() = default;

MapRenderer::~MapRenderer() {
    // 正常情况下由 MapWidget::~MapWidget 在 makeCurrent() 后调用 cleanup()
}

void MapRenderer::cleanup() {
    if (m_roadTexture) {
        delete m_roadTexture;
        m_roadTexture = nullptr;
    }
    if (m_carModel.listId != 0) {
        glDeleteLists(m_carModel.listId, 1);
        m_carModel.listId = 0;
    }
    if (m_busModel.listId != 0) {
        glDeleteLists(m_busModel.listId, 1);
        m_busModel.listId = 0;
    }
}

void MapRenderer::initialize(const AppConfig& config, bool loadRealisticAssets) {
    initializeOpenGLFunctions();
    if (!loadRealisticAssets) return;

    const QString texPath = ConfigLoader::resolvePath(config.map.asphaltTexturePath);
    QImage img(texPath);
    if (!img.isNull()) {
        m_roadTexture = new QOpenGLTexture(img.mirrored());
        m_roadTexture->setMinificationFilter(QOpenGLTexture::LinearMipMapLinear);
        m_roadTexture->setMagnificationFilter(QOpenGLTexture::Linear);
        m_roadTexture->setWrapMode(QOpenGLTexture::Repeat);
    }
    else {
        qDebug() << "MapRenderer: Asphalt texture not found at" << texPath << "- using flat asphalt color.";
    }

    m_carModel = loadObjModel(ConfigLoader::resolvePath(config.map.carModelPath));
    m_busModel = loadObjModel(ConfigLoader::resolvePath(config.map.busModelPath));
}

void MapRenderer::render(const std::shared_ptr<MapData>& data, const AppConfig& config, bool is3D, int style) {
    if (!data) return;

    glDisable(GL_LIGHTING);
    if (style == 1) {
        drawRealisticRoads(data, config);
    }
    else {
        drawFlatRoads(data, config);
    }

    drawVehicles(data, is3D);
}

void MapRenderer::drawVehicles(const std::shared_ptr<MapData>& data, bool is3D) {
    const QString selectedId = data->getSelectedVehicleId();

    for (const auto& veh : data->vehicles()) {
        const float targetH = (veh.length > 6.0f) ? 2.8f : 1.55f;

        glPushMatrix();
        glTranslatef(veh.x, veh.y, 0.1f);
        glRotatef(-veh.angle, 0.0f, 0.0f, 1.0f);

        if (is3D) {
            glEnable(GL_LIGHTING);
            glEnable(GL_NORMALIZE);

            const ObjModel& model = (veh.length > 6.0f) ? m_busModel : m_carModel;
            if (model.listId != 0) {
                glPushMatrix();
                glTranslatef(0.0f, -veh.length / 2.0f, 0.0f);
                glRotatef(90.0f, 1.0f, 0.0f, 0.0f);
                glRotatef(180.0f, 0.0f, 1.0f, 0.0f);

                const float sx = veh.width / std::max(0.001f, model.sizeX);
                const float sy = targetH / std::max(0.001f, model.sizeY);
                const float sz = veh.length / std::max(0.001f, model.sizeZ);
                glScalef(sx, sy, sz);

                glColor3f(veh.color.redF(), veh.color.greenF(), veh.color.blueF());
                glCallList(model.listId);
                glPopMatrix();
            }
            else {
                draw3DVehicle(veh.length, veh.width, targetH, veh.color);
            }

            glDisable(GL_LIGHTING);
        }
        else {
            glDisable(GL_LIGHTING);
            glColor3f(veh.color.redF(), veh.color.greenF(), veh.color.blueF());
            const float len = veh.length;
            const float halfWid = veh.width / 2.0f;
            glRectf(-halfWid, -len, halfWid, 0.0f);

            glColor3f(0.05f, 0.05f, 0.05f);
            glLineWidth(1.0f);
            glBegin(GL_LINE_LOOP);
            glVertex2f(-halfWid, -len);
            glVertex2f(halfWid, -len);
            glVertex2f(halfWid, 0.0f);
            glVertex2f(-halfWid, 0.0f);
            glEnd();
        }

        if (!selectedId.isEmpty() && veh.id == selectedId) {
            glDisable(GL_LIGHTING);
            glDisable(GL_DEPTH_TEST);

            glColor3f(1.0f, 0.2f, 0.2f);
            glLineWidth(3.0f);

            const float len = veh.length;
            const float w = veh.width;
            const float margin = 0.4f;

            if (is3D) {
                const float h = targetH + 0.35f;
                glBegin(GL_LINES);
                glVertex3f(-w / 2 - margin, -len - margin, 0); glVertex3f(w / 2 + margin, -len - margin, 0);
                glVertex3f(w / 2 + margin, -len - margin, 0);  glVertex3f(w / 2 + margin, margin, 0);
                glVertex3f(w / 2 + margin, margin, 0);         glVertex3f(-w / 2 - margin, margin, 0);
                glVertex3f(-w / 2 - margin, margin, 0);        glVertex3f(-w / 2 - margin, -len - margin, 0);

                glVertex3f(-w / 2 - margin, -len - margin, h); glVertex3f(w / 2 + margin, -len - margin, h);
                glVertex3f(w / 2 + margin, -len - margin, h);  glVertex3f(w / 2 + margin, margin, h);
                glVertex3f(w / 2 + margin, margin, h);         glVertex3f(-w / 2 - margin, margin, h);
                glVertex3f(-w / 2 - margin, margin, h);        glVertex3f(-w / 2 - margin, -len - margin, h);

                glVertex3f(-w / 2 - margin, -len - margin, 0); glVertex3f(-w / 2 - margin, -len - margin, h);
                glVertex3f(w / 2 + margin, -len - margin, 0);  glVertex3f(w / 2 + margin, -len - margin, h);
                glVertex3f(w / 2 + margin, margin, 0);         glVertex3f(w / 2 + margin, margin, h);
                glVertex3f(-w / 2 - margin, margin, 0);        glVertex3f(-w / 2 - margin, margin, h);
                glEnd();
            }
            else {
                glBegin(GL_LINE_LOOP);
                glVertex2f(-w / 2 - margin, -len - margin);
                glVertex2f(w / 2 + margin, -len - margin);
                glVertex2f(w / 2 + margin, margin);
                glVertex2f(-w / 2 - margin, margin);
                glEnd();
            }

            glLineWidth(1.0f);
            glEnable(GL_DEPTH_TEST);
        }

        glPopMatrix();
    }
}

void MapRenderer::draw3DVehicle(float length, float width, float height, QColor color) {
    const float h = height;
    const float halfW = width / 2.0f;

    // 车顶 (+Z)
    glColor3f(color.redF(), color.greenF(), color.blueF());
    glBegin(GL_QUADS);
    glNormal3f(0.0f, 0.0f, 1.0f);
    glVertex3f(-halfW, 0.0f, h);
    glVertex3f(halfW, 0.0f, h);
    glVertex3f(halfW, -length, h);
    glVertex3f(-halfW, -length, h);
    glEnd();

    // 左右侧面 (-X / +X)
    QColor sideColor = color.darker(115);
    glColor3f(sideColor.redF(), sideColor.greenF(), sideColor.blueF());
    glBegin(GL_QUADS);
    glNormal3f(-1.0f, 0.0f, 0.0f);
    glVertex3f(-halfW, 0.0f, h);
    glVertex3f(-halfW, -length, h);
    glVertex3f(-halfW, -length, 0.0f);
    glVertex3f(-halfW, 0.0f, 0.0f);

    glNormal3f(1.0f, 0.0f, 0.0f);
    glVertex3f(halfW, 0.0f, h);
    glVertex3f(halfW, 0.0f, 0.0f);
    glVertex3f(halfW, -length, 0.0f);
    glVertex3f(halfW, -length, h);
    glEnd();

    // 车尾 (-Y)
    QColor backColor = color.darker(130);
    glColor3f(backColor.redF(), backColor.greenF(), backColor.blueF());
    glBegin(GL_QUADS);
    glNormal3f(0.0f, -1.0f, 0.0f);
    glVertex3f(-halfW, -length, h);
    glVertex3f(halfW, -length, h);
    glVertex3f(halfW, -length, 0.0f);
    glVertex3f(-halfW, -length, 0.0f);
    glEnd();

    // 车头 (+Y)
    glColor3f(sideColor.redF(), sideColor.greenF(), sideColor.blueF());
    glBegin(GL_QUADS);
    glNormal3f(0.0f, 1.0f, 0.0f);
    glVertex3f(-halfW, 0.0f, h * 0.45f);
    glVertex3f(halfW, 0.0f, h * 0.45f);
    glVertex3f(halfW, 0.0f, 0.0f);
    glVertex3f(-halfW, 0.0f, 0.0f);
    glEnd();

    // 前挡风玻璃 (+Y)
    glColor3f(0.68f, 0.82f, 0.92f);
    glBegin(GL_QUADS);
    glNormal3f(0.0f, 1.0f, 0.0f);
    glVertex3f(-halfW, 0.0f, h);
    glVertex3f(halfW, 0.0f, h);
    glVertex3f(halfW, 0.0f, h * 0.45f);
    glVertex3f(-halfW, 0.0f, h * 0.45f);
    glEnd();
}

void MapRenderer::drawRealisticRoads(const std::shared_ptr<MapData>& data, const AppConfig& config) {
    Q_UNUSED(config);
    if (m_roadTexture) {
        glEnable(GL_TEXTURE_2D);
        m_roadTexture->bind();
        glColor3f(0.32f, 0.32f, 0.32f);
    }
    else {
        glColor3f(0.22f, 0.23f, 0.24f);
    }

    for (const auto& junc : data->junctions()) {
        if (!junc.shape.empty()) {
            glBegin(GL_POLYGON);
            for (const auto& pt : junc.shape) {
                glTexCoord2f(static_cast<float>(pt.x() * 0.2), static_cast<float>(pt.y() * 0.2));
                glVertex2f(static_cast<float>(pt.x()), static_cast<float>(pt.y()));
            }
            glEnd();
        }
    }

    const QColor roadTint = m_roadTexture ? QColor::fromRgbF(0.32f, 0.32f, 0.32f)
        : QColor::fromRgbF(0.22f, 0.23f, 0.24f);
    for (const auto& edge : data->edges()) {
        if (edge.function == "internal") continue;
        for (const auto& lane : edge.lanes) {
            drawWideLane(lane.shape, lane.width, roadTint);
        }
    }

    if (m_roadTexture) {
        m_roadTexture->release();
        glDisable(GL_TEXTURE_2D);
    }

    for (const auto& edge : data->edges()) {
        if (edge.function == "internal") continue;
        int laneCount = edge.lanes.size();
        for (int i = 0; i < laneCount; ++i) {
            const Lane& lane = edge.lanes[i];
            float hW = lane.width / 2.0f;

            if (i < laneCount - 1) {
                if (i == 2) {
                    glColor3f(1.0f, 0.85f, 0.1f);
                    glLineWidth(3.0f);
                    renderSingleLine(lane.shape, hW);
                }
                else {
                    glColor3f(0.95f, 0.95f, 0.95f);
                    glLineWidth(1.5f);
                    renderGeometricDashedLine(lane.shape, hW, 4.0f, 6.0f);
                }
            }

            glColor3f(0.85f, 0.85f, 0.85f);
            glLineWidth(2.0f);
            if (i == 0) renderSingleLine(lane.shape, -hW);
            if (i == laneCount - 1) renderSingleLine(lane.shape, hW);

            drawStopLine(data, lane.shape, lane.width, true);
            drawStopLine(data, lane.shape, lane.width, false);
        }
    }
    glLineWidth(1.0f);
}

void MapRenderer::drawFlatRoads(const std::shared_ptr<MapData>& data, const AppConfig& config) {
    QColor roadColor = config.map.roadColor;
    glColor3f(roadColor.redF(), roadColor.greenF(), roadColor.blueF());
    glLineWidth(config.map.roadLineWidth);

    for (const auto& edge : data->edges()) {
        for (const auto& lane : edge.lanes) {
            glBegin(GL_LINE_STRIP);
            for (const auto& pt : lane.shape) {
                glVertex2f(static_cast<float>(pt.x()), static_cast<float>(pt.y()));
            }
            glEnd();
        }
    }
}

void MapRenderer::drawWideLane(const QVector<QPointF>& shape, float width, QColor color) {
    if (shape.size() < 2) return;
    float halfW = width / 2.0f;
    glColor3f(color.redF(), color.greenF(), color.blueF());
    glBegin(GL_QUAD_STRIP);
    for (int i = 0; i < shape.size(); ++i) {
        QVector2D normal;
        QPointF p = shape[i];
        if (i < shape.size() - 1) {
            QVector2D dir(shape[i + 1].x() - p.x(), shape[i + 1].y() - p.y());
            dir.normalize();
            normal = QVector2D(-dir.y(), dir.x());
        }
        else {
            QVector2D dir(p.x() - shape[i - 1].x(), p.y() - shape[i - 1].y());
            dir.normalize();
            normal = QVector2D(-dir.y(), dir.x());
        }

        if (i > 0 && i < shape.size() - 1) {
            QVector2D d1(shape[i].x() - shape[i - 1].x(), shape[i].y() - shape[i - 1].y());
            QVector2D d2(shape[i + 1].x() - shape[i].x(), shape[i + 1].y() - shape[i].y());
            d1.normalize();
            d2.normalize();
            QVector2D n1(-d1.y(), d1.x());
            QVector2D n2(-d2.y(), d2.x());
            normal = (n1 + n2).normalized();
        }

        QVector2D offset = normal * halfW;
        QPointF pL(p.x() - offset.x(), p.y() - offset.y());
        QPointF pR(p.x() + offset.x(), p.y() + offset.y());
        glTexCoord2f(static_cast<float>(pL.x() * 0.2), static_cast<float>(pL.y() * 0.2));
        glVertex2f(static_cast<float>(pL.x()), static_cast<float>(pL.y()));
        glTexCoord2f(static_cast<float>(pR.x() * 0.2), static_cast<float>(pR.y() * 0.2));
        glVertex2f(static_cast<float>(pR.x()), static_cast<float>(pR.y()));
    }
    glEnd();
}

void MapRenderer::renderSingleLine(const QVector<QPointF>& shape, float offsetValue) {
    if (shape.size() < 2) return;
    glBegin(GL_LINE_STRIP);
    for (int j = 0; j < shape.size(); ++j) {
        QPointF p = shape[j];
        QVector2D dir;
        if (j < shape.size() - 1) dir = QVector2D(shape[j + 1].x() - p.x(), shape[j + 1].y() - p.y());
        else dir = QVector2D(p.x() - shape[j - 1].x(), p.y() - shape[j - 1].y());
        dir.normalize();
        QVector2D normal(-dir.y(), dir.x());

        if (j > 0 && j < shape.size() - 1) {
            QVector2D d1(shape[j].x() - shape[j - 1].x(), shape[j].y() - shape[j - 1].y());
            QVector2D d2(shape[j + 1].x() - shape[j].x(), shape[j + 1].y() - shape[j].y());
            d1.normalize();
            d2.normalize();
            QVector2D n1(-d1.y(), d1.x());
            QVector2D n2(-d2.y(), d2.x());
            normal = (n1 + n2).normalized();
        }

        QPointF pt(p.x() + normal.x() * offsetValue, p.y() + normal.y() * offsetValue);
        glVertex3f(static_cast<float>(pt.x()), static_cast<float>(pt.y()), 0.02f);
    }
    glEnd();
}

void MapRenderer::renderGeometricDashedLine(const QVector<QPointF>& shape, float offsetValue, float dashLen, float gapLen) {
    if (shape.size() < 2) return;
    float totalPatternLen = dashLen + gapLen;
    QVector2D dir(shape[1].x() - shape[0].x(), shape[1].y() - shape[0].y());
    if (dir.lengthSquared() > 0.0001f) dir.normalize();
    else dir = QVector2D(1.0f, 0.0f);

    float worldProjection = static_cast<float>(shape[0].x() * dir.x() + shape[0].y() * dir.y());
    float distanceAlongPath = std::fmod(worldProjection, totalPatternLen);
    if (distanceAlongPath < 0.0f) distanceAlongPath += totalPatternLen;

    glBegin(GL_LINES);
    for (int i = 0; i < shape.size() - 1; ++i) {
        QPointF p1 = shape[i];
        QPointF p2 = shape[i + 1];
        QVector2D dirVec(p2.x() - p1.x(), p2.y() - p1.y());
        float segmentLen = dirVec.length();
        if (segmentLen < 0.0001f) continue;
        dirVec.normalize();
        QVector2D normal(-dirVec.y(), dirVec.x());

        float currentPos = 0.0f;
        while (currentPos < segmentLen) {
            float relPos = std::fmod(distanceAlongPath + currentPos, totalPatternLen);
            if (relPos < dashLen) {
                float drawLen = std::min(dashLen - relPos, segmentLen - currentPos);
                QPointF v1(p1.x() + normal.x() * offsetValue + dirVec.x() * currentPos,
                    p1.y() + normal.y() * offsetValue + dirVec.y() * currentPos);
                QPointF v2(p1.x() + normal.x() * offsetValue + dirVec.x() * (currentPos + drawLen),
                    p1.y() + normal.y() * offsetValue + dirVec.y() * (currentPos + drawLen));
                glVertex3f(static_cast<float>(v1.x()), static_cast<float>(v1.y()), 0.02f);
                glVertex3f(static_cast<float>(v2.x()), static_cast<float>(v2.y()), 0.02f);
                currentPos += drawLen;
            }
            else {
                float skipLen = std::min(totalPatternLen - relPos, segmentLen - currentPos);
                currentPos += skipLen;
            }
        }
        distanceAlongPath += segmentLen;
    }
    glEnd();
}

void MapRenderer::drawStopLine(const std::shared_ptr<MapData>& data, const QVector<QPointF>& shape, float laneWidth, bool isEnd) {
    if (shape.size() < 2 || !data) return;
    QPointF basePt = isEnd ? shape.last() : shape.first();
    QRectF bounds = data->bounds();

    double eps = 1.5;
    if (basePt.x() <= bounds.left() + eps || basePt.x() >= bounds.right() - eps ||
        basePt.y() <= bounds.top() + eps || basePt.y() >= bounds.bottom() - eps) return;

    double dx = isEnd ? (basePt.x() - shape[shape.size() - 2].x()) : (shape[1].x() - basePt.x());
    double dy = isEnd ? (basePt.y() - shape[shape.size() - 2].y()) : (shape[1].y() - basePt.y());
    double len = std::sqrt(dx * dx + dy * dy);
    if (len < 0.0001) return;
    dx /= len;
    dy /= len;

    float halfW = laneWidth / 2.0f;
    float stripeLen = 1.2f;
    int stripeCount = 3;

    glColor3f(1.0f, 1.0f, 1.0f);
    glLineWidth(2.5f);
    glBegin(GL_LINES);
    for (int i = 0; i <= stripeCount; ++i) {
        float t = -1.0f + 2.0f * i / stripeCount;
        float psX = static_cast<float>(basePt.x() + (-dy) * halfW * t);
        float psY = static_cast<float>(basePt.y() + dx * halfW * t);
        float sign = isEnd ? -1.0f : 1.0f;
        float peX = static_cast<float>(psX + dx * stripeLen * sign);
        float peY = static_cast<float>(psY + dy * stripeLen * sign);
        glVertex3f(psX, psY, 0.02f);
        glVertex3f(peX, peY, 0.02f);
    }
    glEnd();
}

MapRenderer::ObjModel MapRenderer::loadObjModel(const QString& filePath) {
    ObjModel result;
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qDebug() << "MapRenderer: Model file not found:" << filePath << "- falling back to 3D box.";
        return result;
    }

    QVector<QVector3D> vertices;
    QVector<QVector3D> normals;
    struct FaceVert { int vIdx = -1; int vnIdx = -1; };
    QVector<QVector<FaceVert>> faces;

    QTextStream in(&file);
    while (!in.atEnd()) {
        QString line = in.readLine().trimmed();
        if (line.isEmpty() || line.startsWith('#')) continue;
        QStringList parts = line.split(' ', Qt::SkipEmptyParts);
        if (parts.isEmpty()) continue;

        if (parts[0] == "v" && parts.size() >= 4) {
            vertices.append(QVector3D(parts[1].toFloat(), parts[2].toFloat(), parts[3].toFloat()));
        }
        else if (parts[0] == "vn" && parts.size() >= 4) {
            normals.append(QVector3D(parts[1].toFloat(), parts[2].toFloat(), parts[3].toFloat()).normalized());
        }
        else if (parts[0] == "f" && parts.size() >= 4) {
            QVector<FaceVert> face;
            for (int i = 1; i < parts.size(); ++i) {
                QStringList sub = parts[i].split('/');
                FaceVert fv;
                int rawV = sub[0].toInt();
                fv.vIdx = (rawV < 0) ? (vertices.size() + rawV) : (rawV - 1);
                if (sub.size() >= 3 && !sub[2].isEmpty()) {
                    int rawVn = sub[2].toInt();
                    fv.vnIdx = (rawVn < 0) ? (normals.size() + rawVn) : (rawVn - 1);
                }
                if (fv.vIdx >= 0 && fv.vIdx < vertices.size()) {
                    face.append(fv);
                }
            }
            if (face.size() >= 3) faces.append(face);
        }
    }
    file.close();

    if (vertices.isEmpty() || faces.isEmpty()) {
        qDebug() << "MapRenderer: Empty OBJ mesh:" << filePath;
        return result;
    }

    // 计算包围盒，将模型 X/Z 居中、底面贴合 Y=0，确保不同来源的 OBJ 均可精确对齐车身
    float minX = std::numeric_limits<float>::max(), maxX = std::numeric_limits<float>::lowest();
    float minY = std::numeric_limits<float>::max(), maxY = std::numeric_limits<float>::lowest();
    float minZ = std::numeric_limits<float>::max(), maxZ = std::numeric_limits<float>::lowest();
    for (const auto& pt : vertices) {
        minX = std::min(minX, pt.x()); maxX = std::max(maxX, pt.x());
        minY = std::min(minY, pt.y()); maxY = std::max(maxY, pt.y());
        minZ = std::min(minZ, pt.z()); maxZ = std::max(maxZ, pt.z());
    }

    const float cx = (minX + maxX) * 0.5f;
    const float cz = (minZ + maxZ) * 0.5f;
    result.sizeX = std::max(0.001f, maxX - minX);
    result.sizeY = std::max(0.001f, maxY - minY);
    result.sizeZ = std::max(0.001f, maxZ - minZ);

    GLuint listId = glGenLists(1);
    glNewList(listId, GL_COMPILE);
    glBegin(GL_TRIANGLES);

    for (const auto& face : faces) {
        // 扇形三角化，同时兼容三角形、四边形及多边形面片
        for (int i = 1; i + 1 < face.size(); ++i) {
            const FaceVert tri[3] = { face[0], face[i], face[i + 1] };
            const QVector3D p0 = vertices[tri[0].vIdx] - QVector3D(cx, minY, cz);
            const QVector3D p1 = vertices[tri[1].vIdx] - QVector3D(cx, minY, cz);
            const QVector3D p2 = vertices[tri[2].vIdx] - QVector3D(cx, minY, cz);
            QVector3D fallbackN = QVector3D::crossProduct(p1 - p0, p2 - p0).normalized();
            const QVector3D pts[3] = { p0, p1, p2 };

            for (int k = 0; k < 3; ++k) {
                if (tri[k].vnIdx >= 0 && tri[k].vnIdx < normals.size()) {
                    const QVector3D& n = normals[tri[k].vnIdx];
                    glNormal3f(n.x(), n.y(), n.z());
                }
                else {
                    glNormal3f(fallbackN.x(), fallbackN.y(), fallbackN.z());
                }
                glVertex3f(pts[k].x(), pts[k].y(), pts[k].z());
            }
        }
    }

    glEnd();
    glEndList();

    result.listId = listId;
    qDebug() << "MapRenderer: Loaded OBJ" << filePath << "verts:" << vertices.size() << "faces:" << faces.size();
    return result;
}