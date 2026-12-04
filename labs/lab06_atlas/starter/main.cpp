// Laborator 6 - Atlase de texturi si texture arrays
//
// Codul de baza afiseaza tot atlasul (resources/textures/atlas.png, 4x4 celule de 64x64) si o
// harta de 8x6 dale; fiecare dala isi alege celula din atlas in fragment shader, dupa atributul aLayer.
// Cerintele complete sunt in README.md.

#include <webgl3d/webgl3d.h>

#include <array>
#include <vector>

namespace {

constexpr int kGrid = 4;      // atlasul are 4x4 celule
constexpr int kCellSize = 64; // de 64x64 pixeli
constexpr int kMapCols = 8;
constexpr int kMapRows = 6;

// Celulele atlasului (vezi tools/generate_atlas.py): 0..7 moneda, 8..15 dale.
enum Tile : int { Grass = 8, Water, Sand, Stone, Brick, Wood, Lava, Snow };

struct QuadVertex {
    glm::vec2 position;
    glm::vec2 texCoord;
};

constexpr std::array<QuadVertex, 6> kQuad = {{
    {{-0.5f, -0.5f}, {0.0f, 0.0f}},
    {{0.5f, -0.5f}, {1.0f, 0.0f}},
    {{0.5f, 0.5f}, {1.0f, 1.0f}},
    {{-0.5f, -0.5f}, {0.0f, 0.0f}},
    {{0.5f, 0.5f}, {1.0f, 1.0f}},
    {{-0.5f, 0.5f}, {0.0f, 1.0f}},
}};

struct TileVertex {
    glm::vec2 position;
    glm::vec2 texCoord;
    float layer;
};

// O harta mica: un lac cu un pod de lemn, nisip pe mal, un zid, lava si zapada in colturi.
int MapTile(int col, int row)
{
    if (row == 0) return col < 6 ? Brick : Snow;
    if (col == 0) return row == kMapRows - 1 ? Lava : Stone;
    const float d = glm::length(glm::vec2(static_cast<float>(col) - 4.5f, (static_cast<float>(row) - 3.0f) * 1.3f));
    if (row == 3 && col >= 3) return Wood;
    if (d < 1.6f) return Water;
    if (d < 2.4f) return Sand;
    return Grass;
}

// Fiecare dala are 6 varfuri; pozitiile sunt in "dale": coloana c, randul r (in jos).
std::vector<TileVertex> BuildTileMap()
{
    std::vector<TileVertex> vertices;
    for (int row = 0; row < kMapRows; ++row) {
        for (int col = 0; col < kMapCols; ++col) {
            const auto layer = static_cast<float>(MapTile(col, row));
            const glm::vec2 origin(static_cast<float>(col), -static_cast<float>(row + 1));
            for (const QuadVertex& q : kQuad) {
                vertices.push_back({origin + q.position + 0.5f, q.texCoord, layer});
            }
        }
    }
    return vertices;
}

GLuint CreateVao(const void* data, GLsizeiptr size, GLuint& vbo)
{
    GLuint vao = 0;
    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);
    glGenBuffers(1, &vbo);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, size, data, GL_STATIC_DRAW);
    return vao;
}

} // namespace

class Lab06 : public webgl3d::Application {
public:
    Lab06() : Application({.title = "Lab 6 - Atlase si texture arrays"}) {}

private:
    void OnInit() override
    {
        spriteShader = webgl3d::gl::Shader(webgl3d::paths::Lab("shaders/sprite.vert"),
                                           webgl3d::paths::Lab("shaders/sprite.frag"));
        tileShader = webgl3d::gl::Shader(webgl3d::paths::Lab("shaders/tilemap.vert"),
                                         webgl3d::paths::Lab("shaders/tilemap.frag"));

        quadVao = CreateVao(kQuad.data(), sizeof(kQuad), quadVbo);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(QuadVertex), nullptr);
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(QuadVertex),
                              reinterpret_cast<const void*>(offsetof(QuadVertex, texCoord)));

        const std::vector<TileVertex> map = BuildTileMap();
        mapVertexCount = static_cast<GLsizei>(map.size());
        mapVao = CreateVao(map.data(), static_cast<GLsizeiptr>(map.size() * sizeof(TileVertex)), mapVbo);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(TileVertex), nullptr);
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(TileVertex),
                              reinterpret_cast<const void*>(offsetof(TileVertex, texCoord)));
        glEnableVertexAttribArray(2);
        glVertexAttribPointer(2, 1, GL_FLOAT, GL_FALSE, sizeof(TileVertex),
                              reinterpret_cast<const void*>(offsetof(TileVertex, layer)));
        glBindVertexArray(0);

        // Texture2D genereaza mipmap-uri si foloseste GL_LINEAR_MIPMAP_LINEAR.
        atlas = webgl3d::gl::Texture2D(webgl3d::paths::Resource("textures/atlas.png"));

        // TODO (cerinta 4): creati un GL_TEXTURE_2D_ARRAY de 64x64 cu 16 straturi (glTexStorage3D)
        //                   si copiati fiecare celula din atlas in stratul ei (glTexSubImage3D).
    }

    void OnShutdown() override
    {
        glDeleteBuffers(1, &quadVbo);
        glDeleteBuffers(1, &mapVbo);
        GLuint vaos[] = {quadVao, mapVao};
        glDeleteVertexArrays(2, vaos);
    }

    void OnRender() override
    {
        glClearColor(0.15f, 0.15f, 0.2f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        // Tot atlasul, in stanga jos.
        spriteShader.Use();
        spriteShader.Set("uAspect", AspectRatio());
        spriteShader.Set("uAtlas", 0);
        atlas.Bind(0);
        spriteShader.Set("uTransform", glm::vec4(-0.9f, -0.5f, 0.8f, 0.8f));
        spriteShader.Set("uUvRect", glm::vec4(0.0f, 0.0f, 1.0f, 1.0f));
        glBindVertexArray(quadVao);
        glDrawArrays(GL_TRIANGLES, 0, 6);

        // TODO (cerinta 1): desenati, mai mare, o singura celula din atlas (uUvRect calculat in C++).
        // TODO (cerinta 2): animati moneda: celula = cadrul curent (0..7), dupa timp.

        // Harta de dale, intr-un singur draw call.
        tileShader.Use();
        tileShader.Set("uAspect", AspectRatio());
        tileShader.Set("uAtlas", 0);
        tileShader.Set("uTransform", glm::vec4(0.1f, 0.1f, glm::vec2(0.175f * tileScale)));
        // TODO (cerinta 3): uInset.  TODO (cerinta 4): uTiles (unitatea 1) si uUseArray.
        // TODO (cerinta 5): uTiling.
        glBindVertexArray(mapVao);
        glDrawArrays(GL_TRIANGLES, 0, mapVertexCount);
        glBindVertexArray(0);
    }

    void OnGui() override
    {
        ImGui::Begin("Laborator 6", nullptr, ImGuiWindowFlags_AlwaysAutoResize);
        ImGui::SliderFloat("Marime dale", &tileScale, 0.1f, 1.0f);
        // TODO (cerinta 1): ImGui::SliderInt "Celula" 0..15.
        // TODO (cerinta 2): ImGui::Checkbox "Animatie" si ImGui::SliderFloat "Cadre/s".
        // TODO (cerinta 3): ImGui::SliderFloat "Margine (texeli)" 0..2.
        // TODO (cerinta 4): ImGui::Checkbox "Texture array".
        // TODO (cerinta 5): ImGui::SliderFloat "Repetare" 1..4.
        ImGui::Text("Rezolvati cerintele din README.md");
        ImGui::End();
    }

    webgl3d::gl::Shader spriteShader;
    webgl3d::gl::Shader tileShader;
    webgl3d::gl::Texture2D atlas;
    GLuint quadVao = 0, quadVbo = 0;
    GLuint mapVao = 0, mapVbo = 0;
    GLsizei mapVertexCount = 0;
    float tileScale = 1.0f;
};

int main()
{
    static Lab06 app;
    return app.Run();
}
