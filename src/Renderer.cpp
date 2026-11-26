#include "Renderer.h"
#include "Board.h"
#include "ChessTimer.h"

#include <cmath>
#include <sstream>

namespace chess {

namespace {

struct PiecePalette {
    sf::Color fill;
    sf::Color shade;
    sf::Color outline;
    sf::Color detail;
};

PiecePalette paletteFor(Color color) {
    if (color == Color::White) {
        return {
            sf::Color(250, 246, 236), // warm ivory
            sf::Color(226, 218, 200), // subtle warm shadow
            sf::Color(36, 32, 28),    // dark espresso outline
            sf::Color(72, 64, 56)     // detail stroke
        };
    }
    return {
        sf::Color(44, 46, 52),        // deep ebony
        sf::Color(66, 69, 78),        // subtle highlight
        sf::Color(18, 18, 22),        // crisp dark outline
        sf::Color(210, 204, 192)      // silver-ivory detail accents
    };
}

// Helper to draw a convex polygon from normalized [0..1] points onto a RenderTarget.
void drawPoly(sf::RenderTarget& target, const std::vector<sf::Vector2f>& pts,
              float scale, sf::Color fill, float expandPx = 0.0f) {
    if (pts.size() < 3) return;

    sf::Vector2f centroid(0.0f, 0.0f);
    for (const auto& p : pts) {
        centroid.x += p.x * scale;
        centroid.y += p.y * scale;
    }
    centroid.x /= static_cast<float>(pts.size());
    centroid.y /= static_cast<float>(pts.size());

    sf::ConvexShape shape(pts.size());
    for (size_t i = 0; i < pts.size(); ++i) {
        sf::Vector2f v(pts[i].x * scale, pts[i].y * scale);
        if (expandPx != 0.0f) {
            sf::Vector2f dir = v - centroid;
            float len = std::sqrt(dir.x * dir.x + dir.y * dir.y);
            if (len > 0.001f) {
                v += (dir / len) * expandPx;
            }
        }
        shape.setPoint(i, v);
    }
    shape.setFillColor(fill);
    target.draw(shape);
}

void drawRectN(sf::RenderTarget& target, float x, float y, float w, float h,
               float scale, sf::Color fill, float expandPx = 0.0f) {
    sf::RectangleShape rect(sf::Vector2f(w * scale + 2.0f * expandPx, h * scale + 2.0f * expandPx));
    rect.setPosition(x * scale - expandPx, y * scale - expandPx);
    rect.setFillColor(fill);
    target.draw(rect);
}

void drawCircleN(sf::RenderTarget& target, float cx, float cy, float r,
                 float scale, sf::Color fill, float expandPx = 0.0f) {
    float radius = r * scale + expandPx;
    sf::CircleShape circle(radius, 40);
    circle.setOrigin(radius, radius);
    circle.setPosition(cx * scale, cy * scale);
    circle.setFillColor(fill);
    target.draw(circle);
}

void drawRoundedBarN(sf::RenderTarget& target, float x1, float x2, float cy, float halfH,
                     float scale, sf::Color fill, float expandPx = 0.0f) {
    drawRectN(target, x1, cy - halfH, x2 - x1, halfH * 2.0f, scale, fill, expandPx);
    drawCircleN(target, x1, cy, halfH, scale, fill, expandPx);
    drawCircleN(target, x2, cy, halfH, scale, fill, expandPx);
}

void drawLineN(sf::RenderTarget& target, sf::Vector2f a, sf::Vector2f b,
               float thickness, float scale, sf::Color color) {
    sf::Vector2f p1(a.x * scale, a.y * scale);
    sf::Vector2f p2(b.x * scale, b.y * scale);
    sf::Vector2f d = p2 - p1;
    float len = std::sqrt(d.x * d.x + d.y * d.y);
    if (len < 0.001f) return;

    sf::RectangleShape line(sf::Vector2f(len, thickness));
    line.setOrigin(0.0f, thickness / 2.0f);
    line.setPosition(p1);
    line.setRotation(std::atan2(d.y, d.x) * 180.0f / 3.14159265f);
    line.setFillColor(color);
    target.draw(line);
}

void renderPieceGeometry(sf::RenderTarget& target, PieceType type, Color color, float S) {
    PiecePalette pal = paletteFor(color);
    const float outlineW = S * 0.026f;

    auto drawBase = [&](sf::Color c, float exp, float halfWidth) {
        float xL = 0.50f - halfWidth;
        float xR = 0.50f + halfWidth;
        // Bottom plinth
        drawRoundedBarN(target, xL + 0.02f, xR - 0.02f, 0.855f, 0.036f, S, c, exp);
        // Stepped molding
        drawPoly(target, {
            {xL + 0.03f, 0.825f},
            {xL + 0.07f, 0.745f},
            {xR - 0.07f, 0.745f},
            {xR - 0.03f, 0.825f}
        }, S, c, exp);
    };

    auto drawBaseDetails = [&](float halfWidth) {
        float xL = 0.50f - halfWidth;
        float xR = 0.50f + halfWidth;
        drawLineN(target, {xL + 0.03f, 0.822f}, {xR - 0.03f, 0.822f}, S * 0.014f, S, pal.detail);
        drawLineN(target, {xL + 0.075f, 0.748f}, {xR - 0.075f, 0.748f}, S * 0.013f, S, pal.detail);
    };

    switch (type) {
        case PieceType::Pawn: {
            auto pass = [&](sf::Color c, float exp) {
                drawBase(c, exp, 0.24f);
                // Body
                drawPoly(target, {
                    {0.34f, 0.745f},
                    {0.42f, 0.44f},
                    {0.58f, 0.44f},
                    {0.66f, 0.745f}
                }, S, c, exp);
                // Collar
                drawRoundedBarN(target, 0.365f, 0.635f, 0.425f, 0.026f, S, c, exp);
                // Head
                drawCircleN(target, 0.50f, 0.285f, 0.130f, S, c, exp);
            };
            pass(pal.outline, outlineW);
            pass(pal.fill, 0.0f);
            drawBaseDetails(0.24f);
            drawLineN(target, {0.38f, 0.445f}, {0.62f, 0.445f}, S * 0.013f, S, pal.detail);
            break;
        }

        case PieceType::Rook: {
            auto pass = [&](sf::Color c, float exp) {
                drawBase(c, exp, 0.27f);
                // Shaft
                drawPoly(target, {
                    {0.32f, 0.745f},
                    {0.35f, 0.36f},
                    {0.65f, 0.36f},
                    {0.68f, 0.745f}
                }, S, c, exp);
                // Corbel flare
                drawPoly(target, {
                    {0.35f, 0.365f},
                    {0.28f, 0.285f},
                    {0.72f, 0.285f},
                    {0.65f, 0.365f}
                }, S, c, exp);
                // Parapet base
                drawRectN(target, 0.28f, 0.225f, 0.44f, 0.065f, S, c, exp);
                // Three crenellations (merlons)
                drawRectN(target, 0.28f, 0.140f, 0.105f, 0.095f, S, c, exp);
                drawRectN(target, 0.4475f, 0.140f, 0.105f, 0.095f, S, c, exp);
                drawRectN(target, 0.615f, 0.140f, 0.105f, 0.095f, S, c, exp);
            };
            pass(pal.outline, outlineW);
            pass(pal.fill, 0.0f);
            drawBaseDetails(0.27f);
            drawLineN(target, {0.355f, 0.362f}, {0.645f, 0.362f}, S * 0.013f, S, pal.detail);
            drawLineN(target, {0.29f, 0.288f}, {0.71f, 0.288f}, S * 0.013f, S, pal.detail);
            break;
        }

        case PieceType::Knight: {
            auto pass = [&](sf::Color c, float exp) {
                drawBase(c, exp, 0.27f);
                // Main neck & shoulder sweep (convex)
                drawPoly(target, {
                    {0.31f, 0.745f},
                    {0.37f, 0.56f},
                    {0.46f, 0.38f},
                    {0.39f, 0.21f},
                    {0.52f, 0.16f},
                    {0.65f, 0.27f},
                    {0.71f, 0.48f},
                    {0.69f, 0.745f}
                }, S, c, exp);
                // Snout & forehead (convex)
                drawPoly(target, {
                    {0.42f, 0.20f},
                    {0.25f, 0.34f},
                    {0.20f, 0.43f},
                    {0.26f, 0.495f},
                    {0.35f, 0.485f},
                    {0.48f, 0.39f},
                    {0.52f, 0.24f}
                }, S, c, exp);
                // Ears (two convex triangles)
                drawPoly(target, {{0.45f, 0.20f}, {0.50f, 0.095f}, {0.55f, 0.19f}}, S, c, exp);
                drawPoly(target, {{0.38f, 0.24f}, {0.39f, 0.125f}, {0.46f, 0.20f}}, S, c, exp);
            };
            pass(pal.outline, outlineW);
            pass(pal.fill, 0.0f);
            drawBaseDetails(0.27f);
            // Eye, nostril, jaw & mane detail
            drawCircleN(target, 0.375f, 0.295f, 0.022f, S, pal.detail);
            drawCircleN(target, 0.255f, 0.440f, 0.016f, S, pal.detail);
            drawLineN(target, {0.57f, 0.25f}, {0.64f, 0.42f}, S * 0.013f, S, pal.detail);
            drawLineN(target, {0.64f, 0.42f}, {0.63f, 0.65f}, S * 0.013f, S, pal.detail);
            break;
        }

        case PieceType::Bishop: {
            auto pass = [&](sf::Color c, float exp) {
                drawBase(c, exp, 0.26f);
                // Lower body
                drawPoly(target, {
                    {0.33f, 0.745f},
                    {0.40f, 0.48f},
                    {0.60f, 0.48f},
                    {0.67f, 0.745f}
                }, S, c, exp);
                // Collar
                drawRoundedBarN(target, 0.35f, 0.65f, 0.475f, 0.027f, S, c, exp);
                // Mitre head (strictly convex octagon)
                drawPoly(target, {
                    {0.41f, 0.455f},
                    {0.34f, 0.355f},
                    {0.355f, 0.245f},
                    {0.44f, 0.165f},
                    {0.56f, 0.165f},
                    {0.645f, 0.245f},
                    {0.66f, 0.355f},
                    {0.59f, 0.455f}
                }, S, c, exp);
                // Finial orb
                drawCircleN(target, 0.50f, 0.125f, 0.042f, S, c, exp);
            };
            pass(pal.outline, outlineW);
            pass(pal.fill, 0.0f);
            drawBaseDetails(0.26f);
            drawLineN(target, {0.37f, 0.49f}, {0.63f, 0.49f}, S * 0.013f, S, pal.detail);
            // Characteristic bishop mitre cleft & cross
            drawLineN(target, {0.57f, 0.22f}, {0.44f, 0.35f}, S * 0.022f, S, pal.detail);
            drawLineN(target, {0.46f, 0.25f}, {0.52f, 0.31f}, S * 0.016f, S, pal.detail);
            break;
        }

        case PieceType::Queen: {
            auto pass = [&](sf::Color c, float exp) {
                drawBase(c, exp, 0.28f);
                // Flared skirt
                drawPoly(target, {
                    {0.31f, 0.745f},
                    {0.365f, 0.50f},
                    {0.635f, 0.50f},
                    {0.69f, 0.745f}
                }, S, c, exp);
                // Collar
                drawRoundedBarN(target, 0.335f, 0.665f, 0.485f, 0.025f, S, c, exp);
                // Crown base
                drawPoly(target, {
                    {0.34f, 0.47f},
                    {0.29f, 0.36f},
                    {0.71f, 0.36f},
                    {0.66f, 0.47f}
                }, S, c, exp);
                // 5 crown points (individual convex triangles)
                drawPoly(target, {{0.295f, 0.385f}, {0.195f, 0.230f}, {0.375f, 0.365f}}, S, c, exp);
                drawPoly(target, {{0.355f, 0.375f}, {0.335f, 0.170f}, {0.455f, 0.365f}}, S, c, exp);
                drawPoly(target, {{0.435f, 0.375f}, {0.500f, 0.145f}, {0.565f, 0.375f}}, S, c, exp);
                drawPoly(target, {{0.545f, 0.365f}, {0.665f, 0.170f}, {0.645f, 0.375f}}, S, c, exp);
                drawPoly(target, {{0.625f, 0.365f}, {0.805f, 0.230f}, {0.705f, 0.385f}}, S, c, exp);
                // 5 crown pearls
                drawCircleN(target, 0.195f, 0.220f, 0.032f, S, c, exp);
                drawCircleN(target, 0.335f, 0.162f, 0.032f, S, c, exp);
                drawCircleN(target, 0.500f, 0.138f, 0.035f, S, c, exp);
                drawCircleN(target, 0.665f, 0.162f, 0.032f, S, c, exp);
                drawCircleN(target, 0.805f, 0.220f, 0.032f, S, c, exp);
            };
            pass(pal.outline, outlineW);
            pass(pal.fill, 0.0f);
            drawBaseDetails(0.28f);
            drawLineN(target, {0.35f, 0.50f}, {0.65f, 0.50f}, S * 0.013f, S, pal.detail);
            drawLineN(target, {0.33f, 0.42f}, {0.67f, 0.42f}, S * 0.012f, S, pal.detail);
            break;
        }

        case PieceType::King: {
            auto pass = [&](sf::Color c, float exp) {
                drawBase(c, exp, 0.28f);
                // Regal torso
                drawPoly(target, {
                    {0.31f, 0.745f},
                    {0.36f, 0.50f},
                    {0.64f, 0.50f},
                    {0.69f, 0.745f}
                }, S, c, exp);
                // Collar
                drawRoundedBarN(target, 0.33f, 0.67f, 0.485f, 0.026f, S, c, exp);
                // Left crown lobe (convex)
                drawPoly(target, {
                    {0.34f, 0.47f},
                    {0.22f, 0.35f},
                    {0.24f, 0.26f},
                    {0.36f, 0.23f},
                    {0.48f, 0.29f},
                    {0.48f, 0.47f}
                }, S, c, exp);
                // Right crown lobe (convex)
                drawPoly(target, {
                    {0.52f, 0.47f},
                    {0.52f, 0.29f},
                    {0.64f, 0.23f},
                    {0.76f, 0.26f},
                    {0.78f, 0.35f},
                    {0.66f, 0.47f}
                }, S, c, exp);
                // Center dome
                drawCircleN(target, 0.50f, 0.34f, 0.095f, S, c, exp);
                // Classic cross on top
                drawRectN(target, 0.468f, 0.085f, 0.064f, 0.185f, S, c, exp);
                drawRectN(target, 0.415f, 0.130f, 0.170f, 0.056f, S, c, exp);
            };
            pass(pal.outline, outlineW);
            pass(pal.fill, 0.0f);
            drawBaseDetails(0.28f);
            drawLineN(target, {0.35f, 0.50f}, {0.65f, 0.50f}, S * 0.013f, S, pal.detail);
            drawLineN(target, {0.50f, 0.28f}, {0.50f, 0.46f}, S * 0.014f, S, pal.detail);
            break;
        }

        default:
            break;
    }
}

} // namespace

Renderer::Renderer(sf::RenderWindow& window, sf::Font& font)
    : window_(window)
    , font_(font)
    , lightSquare_(0xEE, 0xE6, 0xD2)              // #EEE6D2 warm ivory
    , darkSquare_(0x98, 0x6F, 0x4E)               // #986F4E warm walnut
    , highlightColor_(0x1E, 0x9E, 0x5A, 0xA8)     // crisp emerald dot
    , captureHighlightColor_(0xDC, 0x3C, 0x3C, 0xCC)
    , checkColor_(0xE6, 0x2E, 0x38, 0xB8)         // strong check crimson
    , checkBorderColor_(0xFF, 0x55, 0x55, 0xEE)
    , selectedColor_(0xF6, 0xD8, 0x60, 0x99)      // warm golden selection
    , selectedBorderColor_(0xF2, 0xC1, 0x2E, 0xEE)
    , lastMoveColor_(0xD8, 0xB8, 0x48, 0x68)      // subtle amber previous-move highlight
{
    initPieceTextures();
}

int Renderer::pieceTypeIndex(PieceType type) {
    switch (type) {
        case PieceType::King:   return 0;
        case PieceType::Queen:  return 1;
        case PieceType::Rook:   return 2;
        case PieceType::Bishop: return 3;
        case PieceType::Knight: return 4;
        case PieceType::Pawn:   return 5;
        default:                return -1;
    }
}

void Renderer::initPieceTextures() {
    const PieceType types[6] = {
        PieceType::King, PieceType::Queen, PieceType::Rook,
        PieceType::Bishop, PieceType::Knight, PieceType::Pawn
    };
    const Color colors[2] = {Color::White, Color::Black};

    texturesReady_ = true;
    for (int ci = 0; ci < 2; ++ci) {
        for (int ti = 0; ti < 6; ++ti) {
            if (!buildPieceTexture(types[ti], colors[ci], pieceTextures_[ci][ti])) {
                texturesReady_ = false;
            }
        }
    }
}

bool Renderer::buildPieceTexture(PieceType type, Color color, sf::Texture& outTexture) {
    sf::RenderTexture rt;
    sf::ContextSettings ctx;
    ctx.antialiasingLevel = 8;
    if (!rt.create(PIECE_TEX_SIZE, PIECE_TEX_SIZE, ctx)) {
        if (!rt.create(PIECE_TEX_SIZE, PIECE_TEX_SIZE)) {
            return false;
        }
    }

    rt.clear(sf::Color::Transparent);
    renderPieceGeometry(rt, type, color, static_cast<float>(PIECE_TEX_SIZE));
    rt.display();

    outTexture = rt.getTexture();
    outTexture.setSmooth(true);
    return true;
}

void Renderer::drawBoard() {
    // Outer wooden frame
    sf::RectangleShape outerFrame(sf::Vector2f(
        static_cast<float>(BOARD_SIZE + 16),
        static_cast<float>(BOARD_SIZE + 16)));
    outerFrame.setPosition(
        static_cast<float>(BOARD_OFFSET_X - 8),
        static_cast<float>(BOARD_OFFSET_Y - 8));
    outerFrame.setFillColor(sf::Color(52, 37, 27));
    outerFrame.setOutlineColor(sf::Color(96, 70, 52));
    outerFrame.setOutlineThickness(1.5f);
    window_.draw(outerFrame);

    // Inner bevel line
    sf::RectangleShape innerBevel(sf::Vector2f(
        static_cast<float>(BOARD_SIZE + 4),
        static_cast<float>(BOARD_SIZE + 4)));
    innerBevel.setPosition(
        static_cast<float>(BOARD_OFFSET_X - 2),
        static_cast<float>(BOARD_OFFSET_Y - 2));
    innerBevel.setFillColor(sf::Color(36, 25, 18));
    window_.draw(innerBevel);

    for (int row = 0; row < 8; ++row) {
        for (int col = 0; col < 8; ++col) {
            sf::RectangleShape square(sf::Vector2f(
                static_cast<float>(SQUARE_SIZE),
                static_cast<float>(SQUARE_SIZE)));
            square.setPosition(boardToScreen(Position{row, col}));

            // Standard chess coloring: a1 (row=0, col=0) is dark; (row+col)%2 == 1 is light
            bool isLight = (row + col) % 2 == 1;
            square.setFillColor(isLight ? lightSquare_ : darkSquare_);
            window_.draw(square);
        }
    }
    drawCoordinates();
}

void Renderer::drawCoordinates() {
    // File labels (a-h) below the board
    for (int col = 0; col < 8; ++col) {
        sf::Text label;
        label.setFont(font_);
        label.setCharacterSize(13);
        label.setStyle(sf::Text::Bold);
        label.setFillColor(sf::Color(188, 184, 176));
        label.setString(std::string(1, static_cast<char>('a' + col)));
        sf::FloatRect bounds = label.getLocalBounds();
        label.setOrigin(bounds.left + bounds.width / 2.0f, 0.0f);
        label.setPosition(
            static_cast<float>(BOARD_OFFSET_X + col * SQUARE_SIZE + SQUARE_SIZE / 2),
            static_cast<float>(BOARD_OFFSET_Y + BOARD_SIZE + 12));
        window_.draw(label);
    }
    // Rank labels (1-8, with 8 at top and 1 at bottom) to the left of the board
    for (int row = 0; row < 8; ++row) {
        sf::Text label;
        label.setFont(font_);
        label.setCharacterSize(13);
        label.setStyle(sf::Text::Bold);
        label.setFillColor(sf::Color(188, 184, 176));
        label.setString(std::to_string(row + 1));
        sf::FloatRect bounds = label.getLocalBounds();
        label.setOrigin(bounds.left + bounds.width, bounds.top + bounds.height / 2.0f);
        int screenRow = 7 - row;
        label.setPosition(
            static_cast<float>(BOARD_OFFSET_X - 16),
            static_cast<float>(BOARD_OFFSET_Y + screenRow * SQUARE_SIZE + SQUARE_SIZE / 2));
        window_.draw(label);
    }
}

void Renderer::drawPieces(const Board& board, sf::Vector2f draggedPiecePos,
                          const std::optional<DraggedPieceInfo>& draggedPiece,
                          std::optional<Position> draggedFrom) {
    for (int row = 0; row < 8; ++row) {
        for (int col = 0; col < 8; ++col) {
            if (draggedFrom.has_value() && draggedFrom->row == row && draggedFrom->col == col) {
                continue;
            }

            Position pos{row, col};
            Piece piece = board.getPiece(pos);
            if (piece.type == PieceType::None) {
                continue;
            }

            sf::Vector2f center = boardToScreen(pos);
            center.x += SQUARE_SIZE / 2.0f;
            center.y += SQUARE_SIZE / 2.0f;
            drawPieceShape(piece.type, piece.color, center);
        }
    }

    if (draggedPiece.has_value()) {
        drawPieceIcon(draggedPiece->type, draggedPiece->color, draggedPiecePos,
                      static_cast<float>(SQUARE_SIZE) * 1.06f, true);
    }
}

void Renderer::drawPieceIcon(PieceType type, Color color, sf::Vector2f center, float size, bool withShadow) {
    int ti = pieceTypeIndex(type);
    int ci = (color == Color::White) ? 0 : (color == Color::Black ? 1 : -1);
    if (ti < 0 || ci < 0) return;

    if (texturesReady_) {
        float scale = size / static_cast<float>(PIECE_TEX_SIZE);

        if (withShadow) {
            sf::Sprite shadowSprite(pieceTextures_[ci][ti]);
            shadowSprite.setOrigin(PIECE_TEX_SIZE / 2.0f, PIECE_TEX_SIZE / 2.0f);
            shadowSprite.setScale(scale, scale);
            shadowSprite.setPosition(center.x + 2.0f, center.y + 3.5f);
            shadowSprite.setColor(sf::Color(0, 0, 0, 85));
            window_.draw(shadowSprite);
        }

        sf::Sprite sprite(pieceTextures_[ci][ti]);
        sprite.setOrigin(PIECE_TEX_SIZE / 2.0f, PIECE_TEX_SIZE / 2.0f);
        sprite.setScale(scale, scale);
        sprite.setPosition(center);
        window_.draw(sprite);
    } else {
        // Fallback direct geometry draw if RenderTexture creation failed
        renderPieceGeometry(window_, type, color, size);
    }
}

void Renderer::drawPieceShape(PieceType type, Color color, sf::Vector2f center) {
    drawPieceIcon(type, color, center, static_cast<float>(SQUARE_SIZE) * 0.94f, true);
}

void Renderer::drawHighlights(const std::vector<Position>& legalMoves, const Board& board,
                              std::optional<Position> selectedPos) {
    bool isPawnSelected = false;
    if (selectedPos.has_value()) {
        isPawnSelected = (board.getPiece(selectedPos.value()).type == PieceType::Pawn);
    }
    auto epTarget = board.getEnPassantTarget();

    for (const auto& pos : legalMoves) {
        sf::Vector2f screenPos = boardToScreen(pos);
        float cx = screenPos.x + SQUARE_SIZE / 2.0f;
        float cy = screenPos.y + SQUARE_SIZE / 2.0f;

        bool isCapture = !board.getPiece(pos).isEmpty() ||
                         (isPawnSelected && epTarget.has_value() && epTarget.value() == pos);

        if (isCapture) {
            sf::CircleShape ring(SQUARE_SIZE * 0.43f, 40);
            ring.setOrigin(SQUARE_SIZE * 0.43f, SQUARE_SIZE * 0.43f);
            ring.setPosition(cx, cy);
            ring.setFillColor(sf::Color::Transparent);
            ring.setOutlineColor(captureHighlightColor_);
            ring.setOutlineThickness(4.5f);
            window_.draw(ring);
        } else {
            sf::CircleShape dot(13.0f, 32);
            dot.setOrigin(13.0f, 13.0f);
            dot.setPosition(cx, cy);
            dot.setFillColor(highlightColor_);
            window_.draw(dot);
        }
    }
}

void Renderer::drawLastMove(const Move& lastMove) {
    for (const Position& pos : {lastMove.from, lastMove.to}) {
        if (!pos.isValid()) continue;
        sf::RectangleShape rect(sf::Vector2f(
            static_cast<float>(SQUARE_SIZE),
            static_cast<float>(SQUARE_SIZE)));
        rect.setPosition(boardToScreen(pos));
        rect.setFillColor(lastMoveColor_);
        window_.draw(rect);
    }
}

void Renderer::drawCheck(Position kingPos) {
    sf::Vector2f screenPos = boardToScreen(kingPos);

    // Full square crimson tint + crisp inner border so check stands out immediately
    sf::RectangleShape highlight(sf::Vector2f(
        static_cast<float>(SQUARE_SIZE - 4),
        static_cast<float>(SQUARE_SIZE - 4)));
    highlight.setPosition(screenPos.x + 2.0f, screenPos.y + 2.0f);
    highlight.setFillColor(checkColor_);
    highlight.setOutlineColor(checkBorderColor_);
    highlight.setOutlineThickness(2.5f);
    window_.draw(highlight);
}

void Renderer::drawSelectedSquare(Position pos) {
    sf::Vector2f screenPos = boardToScreen(pos);

    sf::RectangleShape highlight(sf::Vector2f(
        static_cast<float>(SQUARE_SIZE - 4),
        static_cast<float>(SQUARE_SIZE - 4)));
    highlight.setPosition(screenPos.x + 2.0f, screenPos.y + 2.0f);
    highlight.setFillColor(selectedColor_);
    highlight.setOutlineColor(selectedBorderColor_);
    highlight.setOutlineThickness(2.0f);
    window_.draw(highlight);
}

void Renderer::drawMoveHistory(const std::vector<Move>& moves) {
    float panelX = static_cast<float>(BOARD_OFFSET_X + BOARD_SIZE + 26);
    float panelY = static_cast<float>(BOARD_OFFSET_Y + 112);
    float panelWidth = 216.0f;
    float panelHeight = 338.0f;

    sf::RectangleShape panel(sf::Vector2f(panelWidth, panelHeight));
    panel.setPosition(panelX, panelY);
    panel.setFillColor(sf::Color(33, 36, 43));
    panel.setOutlineColor(sf::Color(78, 84, 98));
    panel.setOutlineThickness(1.5f);
    window_.draw(panel);

    // Header strip
    sf::RectangleShape header(sf::Vector2f(panelWidth, 34.0f));
    header.setPosition(panelX, panelY);
    header.setFillColor(sf::Color(44, 48, 58));
    window_.draw(header);

    sf::Text title;
    title.setFont(font_);
    title.setCharacterSize(15);
    title.setFillColor(sf::Color(238, 214, 158));
    title.setString("Move History");
    title.setStyle(sf::Text::Bold);
    sf::FloatRect titleBounds = title.getLocalBounds();
    title.setOrigin(titleBounds.left + titleBounds.width / 2.0f, titleBounds.top + titleBounds.height / 2.0f);
    title.setPosition(panelX + panelWidth / 2.0f, panelY + 17.0f);
    window_.draw(title);

    float entryY = panelY + 42.0f;
    float rowH = 22.0f;
    int maxVisibleRows = static_cast<int>((panelHeight - 50.0f) / rowH);
    int totalFullMoves = static_cast<int>((moves.size() + 1) / 2);
    int startFullMove = 0;
    if (totalFullMoves > maxVisibleRows) {
        startFullMove = totalFullMoves - maxVisibleRows;
    }

    size_t startIdx = static_cast<size_t>(startFullMove * 2);
    int moveNumber = startFullMove + 1;
    int rowIdx = 0;

    for (size_t i = startIdx; i < moves.size() && entryY + rowH <= panelY + panelHeight - 4.0f; i += 2) {
        if (rowIdx % 2 == 1) {
            sf::RectangleShape rowBg(sf::Vector2f(panelWidth - 8.0f, rowH));
            rowBg.setPosition(panelX + 4.0f, entryY - 2.0f);
            rowBg.setFillColor(sf::Color(40, 44, 52));
            window_.draw(rowBg);
        }

        // Move number column
        sf::Text numText;
        numText.setFont(font_);
        numText.setCharacterSize(13);
        numText.setFillColor(sf::Color(145, 150, 165));
        numText.setString(std::to_string(moveNumber) + ".");
        numText.setPosition(panelX + 10.0f, entryY);
        window_.draw(numText);

        // White's move
        bool isLastWhite = (i == moves.size() - 1);
        sf::Text whiteMove;
        whiteMove.setFont(font_);
        whiteMove.setCharacterSize(13);
        whiteMove.setStyle(isLastWhite ? sf::Text::Bold : sf::Text::Regular);
        whiteMove.setFillColor(isLastWhite ? sf::Color(246, 218, 128) : sf::Color(225, 228, 235));
        whiteMove.setString(moves[i].toNotation());
        whiteMove.setPosition(panelX + 44.0f, entryY);
        window_.draw(whiteMove);

        // Black's move
        if (i + 1 < moves.size()) {
            bool isLastBlack = (i + 1 == moves.size() - 1);
            sf::Text blackMove;
            blackMove.setFont(font_);
            blackMove.setCharacterSize(13);
            blackMove.setStyle(isLastBlack ? sf::Text::Bold : sf::Text::Regular);
            blackMove.setFillColor(isLastBlack ? sf::Color(246, 218, 128) : sf::Color(225, 228, 235));
            blackMove.setString(moves[i + 1].toNotation());
            blackMove.setPosition(panelX + 128.0f, entryY);
            window_.draw(blackMove);
        }

        entryY += rowH;
        ++moveNumber;
        ++rowIdx;
    }
}

void Renderer::drawTimers(const ChessTimer& whiteTimer, const ChessTimer& blackTimer, Color currentTurn) {
    float panelX = static_cast<float>(BOARD_OFFSET_X + BOARD_SIZE + 26);
    float panelW = 216.0f;

    auto drawClockCard = [&](const std::string& labelStr, const ChessTimer& timer, float yPos,
                             bool isActive, bool isWhiteCard) {
        bool lowTime = (timer.getInitialTime() > 0.0f && timer.getTimeRemaining() < 30.0f);

        sf::RectangleShape card(sf::Vector2f(panelW, 46.0f));
        card.setPosition(panelX, yPos);
        if (isWhiteCard) {
            card.setFillColor(isActive ? sf::Color(242, 238, 226) : sf::Color(196, 192, 182));
        } else {
            card.setFillColor(isActive ? sf::Color(54, 58, 68) : sf::Color(36, 39, 46));
        }
        card.setOutlineColor(isActive
            ? (lowTime ? sf::Color(235, 85, 85) : sf::Color(238, 200, 96))
            : sf::Color(78, 84, 98));
        card.setOutlineThickness(isActive ? 2.5f : 1.0f);
        window_.draw(card);

        // Active turn indicator dot
        if (isActive) {
            sf::CircleShape dot(5.0f);
            dot.setOrigin(5.0f, 5.0f);
            dot.setPosition(panelX + 16.0f, yPos + 23.0f);
            dot.setFillColor(lowTime ? sf::Color(235, 70, 70) : sf::Color(60, 195, 115));
            window_.draw(dot);
        }

        sf::Text nameText;
        nameText.setFont(font_);
        nameText.setCharacterSize(15);
        nameText.setStyle(sf::Text::Bold);
        nameText.setFillColor(isWhiteCard ? sf::Color(42, 42, 48) : sf::Color(225, 228, 235));
        nameText.setString(labelStr);
        sf::FloatRect nb = nameText.getLocalBounds();
        nameText.setOrigin(nb.left, nb.top + nb.height / 2.0f);
        nameText.setPosition(panelX + 28.0f, yPos + 23.0f);
        window_.draw(nameText);

        sf::Text timeText;
        timeText.setFont(font_);
        timeText.setCharacterSize(20);
        timeText.setStyle(sf::Text::Bold);
        if (lowTime && isActive) {
            timeText.setFillColor(sf::Color(215, 45, 45));
        } else {
            timeText.setFillColor(isWhiteCard ? sf::Color(28, 28, 34) : sf::Color(246, 244, 236));
        }
        timeText.setString(timer.getFormattedTime());
        sf::FloatRect tb = timeText.getLocalBounds();
        timeText.setOrigin(tb.left + tb.width, tb.top + tb.height / 2.0f);
        timeText.setPosition(panelX + panelW - 14.0f, yPos + 23.0f);
        window_.draw(timeText);
    };

    drawClockCard("Black", blackTimer, static_cast<float>(BOARD_OFFSET_Y), currentTurn == Color::Black, false);
    drawClockCard("White", whiteTimer, static_cast<float>(BOARD_OFFSET_Y + 54), currentTurn == Color::White, true);
}

void Renderer::drawGameStatus(const std::string& status) {
    if (status.empty()) return;

    float y = static_cast<float>(BOARD_OFFSET_Y + BOARD_SIZE + 38);

    sf::RectangleShape bg(sf::Vector2f(static_cast<float>(BOARD_SIZE), 36.0f));
    bg.setPosition(static_cast<float>(BOARD_OFFSET_X), y);
    bg.setFillColor(sf::Color(33, 36, 43));
    bg.setOutlineColor(sf::Color(78, 84, 98));
    bg.setOutlineThickness(1.5f);
    window_.draw(bg);

    bool isCheckMsg = (status.find("check") != std::string::npos);

    sf::Text statusText;
    statusText.setFont(font_);
    statusText.setCharacterSize(16);
    statusText.setStyle(sf::Text::Bold);
    statusText.setFillColor(isCheckMsg ? sf::Color(255, 130, 130) : sf::Color(242, 224, 174));
    statusText.setString(status);
    sf::FloatRect bounds = statusText.getLocalBounds();
    statusText.setOrigin(bounds.left + bounds.width / 2.0f, bounds.top + bounds.height / 2.0f);
    statusText.setPosition(
        static_cast<float>(BOARD_OFFSET_X) + BOARD_SIZE / 2.0f,
        y + 18.0f);
    window_.draw(statusText);
}

void Renderer::drawControlsHint() {
    float panelX = static_cast<float>(BOARD_OFFSET_X + BOARD_SIZE + 26);
    float startY = static_cast<float>(BOARD_OFFSET_Y + 468);

    sf::Text hint;
    hint.setFont(font_);
    hint.setCharacterSize(12);
    hint.setFillColor(sf::Color(165, 165, 175));
    hint.setString("Shortcuts:\nCtrl+Z  Undo\nCtrl+S  Save\nCtrl+L  Load\nR  Restart   Esc  Menu");
    hint.setPosition(panelX + 4.0f, startY);
    window_.draw(hint);
}

std::optional<Position> Renderer::screenToBoard(sf::Vector2i mousePos) const {
    int x = mousePos.x - BOARD_OFFSET_X;
    int y = mousePos.y - BOARD_OFFSET_Y;

    if (x < 0 || x >= BOARD_SIZE || y < 0 || y >= BOARD_SIZE) {
        return std::nullopt;
    }

    int col = x / SQUARE_SIZE;
    int screenRow = y / SQUARE_SIZE;
    int row = 7 - screenRow;

    if (row >= 0 && row < 8 && col >= 0 && col < 8) {
        return Position{row, col};
    }
    return std::nullopt;
}

sf::Vector2f Renderer::boardToScreen(Position pos) const {
    int screenRow = 7 - pos.row;
    return sf::Vector2f(
        static_cast<float>(BOARD_OFFSET_X + pos.col * SQUARE_SIZE),
        static_cast<float>(BOARD_OFFSET_Y + screenRow * SQUARE_SIZE));
}

} // namespace chess
