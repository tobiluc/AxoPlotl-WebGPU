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

  constexpr size_t MAX_SNAKE_SIZE = 1000;

  /// Note that AxoPlotl is not designed as a Game Engine.
  /// Nevertheless one can have some fun with it as demonstrated
  /// here with a simple Snake Game.
  class QuadSnake : public ObjectBase
  {
    public:
        VolMesh mesh_;
        std::vector<OVM::FH> snake_faces_;

        MeshHalfFaceRenderer base_renderer_;
        MeshHalfFaceRenderer snake_renderer_;
        MeshHalfFaceRenderer apple_renderer_;

        VolMeshBuffers base_buffers_;
        VolMeshBuffers snake_buffers_;
        VolMeshBuffers apple_buffers_;
        
        float dt_count_ = 0;
        float move_time_ = 0.2f; // Seconds per move
        enum State : int {PLAYING, VICTORY, GAMEOVER} state_ = State::PLAYING;

    QuadSnake(Scene* _scene, VolMesh&& _mesh) :
        ObjectBase(_scene, "Snake", false),
        mesh_(std::move(_mesh))
    {}
    void init() override {
        // For the Apple and Snake, we only update the positions later
        auto create_faces_mesh = [](const size_t _n) -> VolMesh {
            VolMesh temp;
            for (size_t i = 0; i < _n; ++i) {
                temp.add_face({
                    temp.add_vertex({0,0,0}),
                    temp.add_vertex({1,0,0}),
                    temp.add_vertex({1,1,0}),
                    temp.add_vertex({0,1,0})
                });
            }
            return temp;
        };
        const auto& render_context =  scene().app().render_context();
        const auto& device = render_context.device;
        snake_buffers_.create_buffers(create_faces_mesh(MAX_SNAKE_SIZE), device);
        snake_renderer_.init(id(), render_context, snake_buffers_.vertices_positions, snake_buffers_.halffaces_indices, snake_buffers_.halffaces_normals);
        apple_buffers_.create_buffers(create_faces_mesh(1), device);
        apple_renderer_.init(id(), render_context, apple_buffers_.vertices_positions, apple_buffers_.halffaces_indices, apple_buffers_.halffaces_normals);

        // Init the "Board"
        base_buffers_.create_buffers(mesh_, device);
        base_renderer_.init(id(), render_context, base_buffers_.vertices_positions, base_buffers_.halffaces_indices, base_buffers_.halffaces_normals);
      
        // Add Viewport Callback to display current Score
        // scene().app().viewport().set_callback([&](ImDrawList* _drawlist, const ImVec2 _pos) {
        // std::string text = std::format("Controls: WASD\nScore: {}", size());
        // _drawlist->AddText(
        //     _pos,
        //     IM_COL32(255, 255, 255, 255),
        //     text.c_str()
        // );
        // });
    }
    void cleanup() override {};
    void render(
        wgpu::RenderPassEncoder _render_pass,
        const ViewSize& _view_size,
        const Mat4x4& _view,
        const Mat4x4& _proj) override
    {
        MVP mvp{
          .model = Mat4x4(1),
          .view = _view,
          .proj = _proj
        };
        // Render "Board"
        base_renderer_.render(_view_size, _render_pass, mvp);

        snake_renderer_.render(_view_size, _render_pass, mvp);

        apple_renderer_.render(_view_size, _render_pass, mvp);
    }
    void recompute_bounding_box() override {
        bbox_.reset();
        for (const auto& pos : mesh_.vertex_positions()) {
            bbox_.expand_with_point(pos);
        }
    }
    void update(float _dt) override
    {
      switch (state_) {
      case PLAYING:
      {
        // Vec2i new_dir = direction_;
        // if (ImGui::IsKeyPressed(ImGuiKey_A)) {new_dir = {-1,0};}
        // else if (ImGui::IsKeyPressed(ImGuiKey_D)) {new_dir = {1,0};}
        // else if (ImGui::IsKeyPressed(ImGuiKey_S)) {new_dir = {0,-1};}
        // else if (ImGui::IsKeyPressed(ImGuiKey_W)) {new_dir = {0,1};}
        // if (new_dir != -direction_) {direction_ = new_dir;}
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
        // dt_count_ += _dt;
        // while (dt_count_ >= move_time_) {
        //   dt_count_ -= move_time_;

        //   const bool ate_apple = (parts_[0] + direction_) == apple_;

        //   const auto old_tail = parts_.back();

        //   // Move body (from tail to head)
        //   for (int i = static_cast<int>(parts_.size()) - 1; i >= 1; --i) {
        //       parts_[i] = parts_[i - 1];
        //   }

        //   // Move head
        //   parts_[0] += direction_;

        //   // Loop around
        //   if (parts_[0].x < MIN_POS.x) {parts_[0].x = MAX_POS.x;}
        //   if (parts_[0].x > MAX_POS.x) {parts_[0].x = MIN_POS.x;}
        //   if (parts_[0].y < MIN_POS.y) {parts_[0].y = MAX_POS.y;}
        //   if (parts_[0].y > MAX_POS.y) {parts_[0].y = MIN_POS.y;}

        //   // Dead?
        //   for (int i = 1; i < parts_.size(); ++i) {
        //     if (parts_[i] == parts_[0]) {
        //       state_ = State::GAMEOVER;
        //     }
        //   }

        //   // Grow
        //   if (ate_apple && parts_.size() < MAX_SNAKE_SIZE) {
        //       parts_.push_back(old_tail);

        //       // Spawn new Apple
        //       bool occupied;
        //       do {
        //           apple_.x = randomInt(MIN_POS.x, MAX_POS.x);
        //           apple_.y = randomInt(MIN_POS.y, MAX_POS.y);
        //           occupied = false;
        //           for (const auto& part : parts_) {
        //               if (part == apple_) {
        //                   occupied = true;
        //                   break;
        //               }
        //           }
        //       } while (occupied);
        //     }
        // }
        // trigger_scene_redraw();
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
    VolMesh base_mesh;
    io::read_mesh("../../../../assets/meshes/sphere.obj", base_mesh);
    auto snake = AxoPlotl::AxoPlotl().scene().add_object<QuadSnake>(std::move(base_mesh));
    
    AxoPlotl::AxoPlotl().scene().settings.zoom_to_new_object = false;
    AxoPlotl::AxoPlotl().scene().settings.clear_color = {0.f,0.f,0.f};
    AxoPlotl::AxoPlotl().scene().settings.show_axis_cross = false;

    // AxoPlotl::AxoPlotl().scene().camera().set_orbit_distance(30);
    // AxoPlotl::AxoPlotl().scene().camera().set_fixed_orthographic_size(GAME_WIDTH, GAME_HEIGHT);
    // AxoPlotl::AxoPlotl().scene().camera().locked() = true;
    
    AxoPlotl::AxoPlotl().run();
    AxoPlotl::AxoPlotl().cleanup();
    return 0;
}
