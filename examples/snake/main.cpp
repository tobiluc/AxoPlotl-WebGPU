#include <AxoPlotl/AxoPlotl.hpp>
#include <random>

int randomInt(int min, int max) {
    static std::random_device rd;
    static std::mt19937 gen(rd());
    std::uniform_int_distribution<int> dist(min, max);
    return dist(gen);
}

int main()
{
  using namespace AxoPlotl;

  using Vec2i = glm::vec<2,int>;
  constexpr int GAME_WIDTH = 16;
  constexpr int GAME_HEIGHT = 12;
  constexpr Vec2i MIN_POS = {-GAME_WIDTH/2, -GAME_HEIGHT/2};
  constexpr Vec2i MAX_POS = {GAME_WIDTH/2-1, GAME_HEIGHT/2-1};
  constexpr size_t MAX_SNAKE_SIZE = 1000;

  /// Note that AxoPlotl is not designed as a Game Engine.
  /// Nevertheless one can have some fun with it as demonstrated
  /// here with a simple Snake Game.
  class SnakeObject : public ObjectBase
  {
    public:
      MeshHalfFaceRenderer f_renderer_;
      VolMeshBuffers buffers_;
      std::vector<Vec2i> parts_ = {{0,0}};
      Vec2i direction_ = {1,0};
      float dt_count_ = 0;
      float move_time_ = 0.2f; // Seconds per move
      Vec2i apple_ = {-4,0};
      bool render_apple_ = false;
      enum State : int {PLAYING, VICTORY, GAMEOVER} state_ = State::PLAYING;

    SnakeObject(Scene* _scene) :
      ObjectBase(_scene, "Snake", false),
      f_renderer_(MAX_SNAKE_SIZE+1) // we want MAX_SIZE + 1 many draw calls for the single face
    {}
    size_t size() const {return parts_.size();}
    Vec2i part(int _i) const {return parts_[_i];}
    void init() override {
      // Add a Face for the Snake which is rendered n times + 1 time for the apple
      VolMesh square;
      square.add_face({
        square.add_vertex({0,0,0}),
        square.add_vertex({1,0,0}),
        square.add_vertex({1,1,0}),
        square.add_vertex({0,1,0})
      });
      buffers_.create_buffers(square, scene().app().render_context().device, VolMeshBuffers::Flag::INIT_FACE_BUFFERS);
      f_renderer_.init(id(), scene().app().render_context(), buffers_.vertices_positions, buffers_.halffaces_indices, buffers_.halffaces_normals);

      // Add Viewport Callback to display current Score
      scene().app().viewport().set_callback([&](ImDrawList* _drawlist, const ImVec2 _pos) {
        std::string text = std::format("Controls: WASD\nScore: {}", size());
        _drawlist->AddText(
            _pos,
            IM_COL32(255, 255, 255, 255),
            text.c_str()
        );
      });
    }
    void cleanup() override {};
    void render(
        wgpu::RenderPassEncoder _render_pass,
        const ViewSize& _view_size,
        const Mat4x4& _view,
        const Mat4x4& _proj) override
    {
      render_apple_ = !render_apple_;
        MVP mvp{
          .model = Mat4x4(1),
          .view = _view,
          .proj = _proj
        };
        // Render Snake
        f_renderer_.ambient() = {0,1,0,1}; // green
        for (int i = 0; i < parts_.size(); ++i) {
          mvp.model = glm::translate(Mat4x4(1), Vec3(parts_[i].x, parts_[i].y, 0.0f));
          f_renderer_.render(_view_size, _render_pass, mvp);
        }
        // Render Apple
        f_renderer_.ambient() = {1,0,0,1}; // red
        mvp.model = glm::translate(Mat4x4(1), Vec3(apple_.x, apple_.y, 0.0f));
        f_renderer_.render(_view_size, _render_pass, mvp);
    }
    void recompute_bounding_box() override {
      bbox_.reset();
      for (int i = 0; i < parts_.size(); ++i) {
        bbox_.expand_with_point(Vec3(parts_[i].x, parts_[i].y, 0.0f));
      }
    }
    void update(float _dt) override
    {
      switch (state_) {
      case PLAYING:
      {
        Vec2i new_dir = direction_;
        if (ImGui::IsKeyPressed(ImGuiKey_A)) {new_dir = {-1,0};}
        else if (ImGui::IsKeyPressed(ImGuiKey_D)) {new_dir = {1,0};}
        else if (ImGui::IsKeyPressed(ImGuiKey_S)) {new_dir = {0,-1};}
        else if (ImGui::IsKeyPressed(ImGuiKey_W)) {new_dir = {0,1};}
        if (new_dir != -direction_) {direction_ = new_dir;}
        break;
      }
      case VICTORY:
        break;
      case GAMEOVER:
        break;
      }
    }
    void fixed_update(float _dt) override
    {
      switch (state_) {
      case PLAYING:
      {
        dt_count_ += _dt;
        while (dt_count_ >= move_time_) {
          dt_count_ -= move_time_;

          const bool ate_apple = (parts_[0] + direction_) == apple_;

          const auto old_tail = parts_.back();

          // Move body (from tail to head)
          for (int i = static_cast<int>(parts_.size()) - 1; i >= 1; --i) {
              parts_[i] = parts_[i - 1];
          }

          // Move head
          parts_[0] += direction_;

          // Loop around
          if (parts_[0].x < MIN_POS.x) {parts_[0].x = MAX_POS.x;}
          if (parts_[0].x > MAX_POS.x) {parts_[0].x = MIN_POS.x;}
          if (parts_[0].y < MIN_POS.y) {parts_[0].y = MAX_POS.y;}
          if (parts_[0].y > MAX_POS.y) {parts_[0].y = MIN_POS.y;}

          // Dead?
          for (int i = 1; i < parts_.size(); ++i) {
            if (parts_[i] == parts_[0]) {
              state_ = State::GAMEOVER;
            }
          }

          // Grow
          if (ate_apple && parts_.size() < MAX_SNAKE_SIZE) {
              parts_.push_back(old_tail);

              // Spawn new Apple
              bool occupied;
              do {
                  apple_.x = randomInt(MIN_POS.x, MAX_POS.x);
                  apple_.y = randomInt(MIN_POS.y, MAX_POS.y);
                  occupied = false;
                  for (const auto& part : parts_) {
                      if (part == apple_) {
                          occupied = true;
                          break;
                      }
                  }
              } while (occupied);
            }
        }
        trigger_scene_redraw();
        break;
      }
      case VICTORY:
      case GAMEOVER:
        break;
      }
    }
  };

    Config cfg;
    cfg.window_title = "AxoPlotl - Snake Demo";
    cfg.inspector_enabled = false;
    if (!AxoPlotl::AxoPlotl().init(cfg)) {
      std::cerr << "Failed to initialize AxoPlotl" << std::endl;
      return 1;
    }
    auto snake = AxoPlotl::AxoPlotl().scene().add_object<SnakeObject>();
    AxoPlotl::AxoPlotl().set_inspector_callback([&](Application* _app) {
      ImGui::Text("Controls: WASD");
      ImGui::Text("Score: %zu", snake->size());
    });

    AxoPlotl::AxoPlotl().scene().settings.zoom_to_new_object = false;
    AxoPlotl::AxoPlotl().scene().settings.clear_color = {0.f,0.f,0.f};
    AxoPlotl::AxoPlotl().scene().settings.show_axis_cross = false;

    AxoPlotl::AxoPlotl().scene().camera().set_orbit_distance(30);
    AxoPlotl::AxoPlotl().scene().camera().set_fixed_orthographic_size(GAME_WIDTH, GAME_HEIGHT);
    AxoPlotl::AxoPlotl().scene().camera().locked() = true;
    
    AxoPlotl::AxoPlotl().run();
    AxoPlotl::AxoPlotl().cleanup();
    return 0;
}
