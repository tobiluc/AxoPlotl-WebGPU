#include "OpenVolumeMeshObject.hpp"
#include "AxoPlotl/gui/widgets/draw_basic_renderer_settings.hpp"
#include "AxoPlotl/gui/widgets/draw_toggle.hpp"
#include "AxoPlotl/gui/widgets/input_matrix.hpp"
#include "AxoPlotl/properties/property_calculations.hpp"
#include "IconsFontAwesome7.h"
#include "imgui.h"
#include <AxoPlotl/core/Application.hpp>
#include <OpenVolumeMesh/IO/ovmb_write.hh>
#include <ImGuiFileDialog.h>

namespace AxoPlotl
{
OpenVolumeMeshObject::OpenVolumeMeshObject(
    internal::Scene* _scene,
    VolMesh &&_mesh,
    const std::optional<std::filesystem::path>& _filepath)
    :
    ObjectBase(_scene, ""),
    mesh_(std::make_shared<VolMesh>(std::move(_mesh))),
    buffers_(mesh_),
    filepath_(_filepath)
{
    this->name_ = _filepath.has_value()?
                      _filepath.value().stem().string() :
                      "New Volume Mesh Object " + std::to_string(id());

    if (_filepath.has_value()) {
        // std::cerr << _filepath.value() << std::endl;
        auto filename_prop = mesh_->request_mesh_property<std::string>("AxoPlotl::filepath");
        mesh_->set_persistent(filename_prop);
        filename_prop[OVM::MeshHandle(0)] = *_filepath;
    }
}

bool OpenVolumeMeshObject::on_mouse_just_pressed(const Picker::Pixel& _p, const Mouse::Button _button)
{
    const auto& device = scene()->app()->render_context().device;
    switch (pick_mode_)
    {
        case PickMode::PROP_VIS:
        {
            if (_button == Mouse::Button::RIGHT) {
                request_popup();
            }
            return true;
        }
        case PickMode::MINECRAFT:
        {
            switch(minecraft_state_.mode)
            {
            case MinecraftState::Mode::ADD:
            {
                buffers_.mesh_bits.enable_buffer_write();
                if (_p.entity.entity_type == Picker::EntityType::CELL) {
                    OVM::CH ch(_p.entity.entity_index);
                    if (ch.is_valid()) {
                        for (auto ch2 : mesh().cell_cells(ch)) {
                            buffers_.mesh_bits.set_cell_bit(ch2, true);
                        }
                    }
                }
                return true;
            }
            case MinecraftState::Mode::SUB:
            {
                 buffers_.mesh_bits.enable_buffer_write();
                if (_p.entity.entity_type == Picker::EntityType::CELL) {
                    OVM::CH ch(_p.entity.entity_index);
                    if (ch.is_valid()) {
                        buffers_.mesh_bits.set_cell_bit(ch, false);
                    }
                }
                return true;
            }
            default: break;
            }
        }
        default: break;
    }
    return false;
}

bool OpenVolumeMeshObject::on_mouse_down(const Picker::Pixel& _p, const Mouse::Button _button)
{
    return false;
}

void OpenVolumeMeshObject::draw_settings_ui()
{
    draw_name_input_ui();

    if (ImGui::CollapsingHeader("Rendering", ImGuiTreeNodeFlags_DefaultOpen))
    {
        auto draw_entity_renderer_settings = [](const char* name, auto& renderer) {
            ImGui::PushID(name);
            gui::Toggle(renderer.enabled());
            ImGui::SameLine();
            if (ImGui::CollapsingHeader(name)) {
                ImGui::Indent();
                gui::draw_basic_renderer_settings(renderer);
                ImGui::Unindent();
            }

            ImGui::PopID();
        };

        draw_entity_renderer_settings("Vertices", renderers_.entity_renderer<OVM::Entity::Vertex>());
        draw_entity_renderer_settings("Edges", renderers_.entity_renderer<OVM::Entity::Edge>());
        draw_entity_renderer_settings("Faces", renderers_.entity_renderer<OVM::Entity::Face>());
        draw_entity_renderer_settings("Cells", renderers_.entity_renderer<OVM::Entity::Cell>());
        // draw_entity_renderer_settings("Vectors", renderers_.vector3_renderer());
        // draw_entity_renderer_settings("Matrices", renderers_.matrix3x3_renderer());
    }

    // Clip Box
    // Each entity technically has their own, but we
    // just modify all at once.
    if (ImGui::CollapsingHeader("Clip Box")) {
        const auto& bbox = bounding_box();
        ClipBox& cb = renderers_.entity_renderer<OVM::Entity::Vertex>().clip_box();
        gui::draw_clipbox_settings(cb, bbox);
        renderers_.set_clip_box(cb);
    }

    if (ImGui::CollapsingHeader("Transform")) {
        if (gui::Matrix("Transform", 4, 4, &transform_[0][0])) {
            recompute_bounding_box();
        }
        if (ImGui::Button(ICON_FA_ROTATE_LEFT)) {
            transform_ = Mat4x4(1);
        }
        ImGui::SetItemTooltip("Reset Transform to Identity");
    }
}

void OpenVolumeMeshObject::draw_info_ui()
{
    ImGui::Text("V/E/F/C = %zu/%zu/%zu/%zu",
        mesh().n_vertices(), mesh().n_edges(),
        mesh().n_faces(), mesh().n_cells());
    ImGui::Text("BBox Min (%f, %f, %f)",
        bbox_.min()[0], bbox_.min()[1], bbox_.min()[2]);
    ImGui::Text("BBox Max (%f, %f, %f)",
        bbox_.max()[0], bbox_.max()[1], bbox_.max()[2]);
}

void OpenVolumeMeshObject::set_mesh_region_from_selected_prop()
{
    if (!prop_vis_.has_prop_selected()) {return;}
    const auto& device = scene()->app()->render_context().device;
    auto p = prop_vis_.selected_prop_info().value();
    switch (p.entity_type) {
    case OpenVolumeMesh::EntityType::Vertex:
    {
        buffers_.mesh_bits.disable_buffer_write();
        buffers_.mesh_bits.c_bits().write_all_bits(device, false);
        for (OVM::VH vh : mesh().vertices()) {
            bool v = prop_vis_.prop<OVM::Entity::Vertex>().settings_->is_visible(vh.idx());
            if (v) {
                for (OVM::CH ch : mesh().vertex_cells(vh)) {
                    buffers_.mesh_bits.set_cell_bit(ch, v);
                }
            }
        }
        buffers_.mesh_bits.enable_buffer_write();
        buffers_.mesh_bits.c_bits().write_data(device);
        break;
    }
    case OpenVolumeMesh::EntityType::Edge:
    {
        buffers_.mesh_bits.disable_buffer_write();
        buffers_.mesh_bits.c_bits().write_all_bits(device, false);
        for (OVM::EH eh : mesh().edges()) {
            bool v = prop_vis_.prop<OVM::Entity::Edge>().settings_->is_visible(eh.idx());
            if (v) {
                for (OVM::CH ch : mesh().edge_cells(eh)) {
                    buffers_.mesh_bits.set_cell_bit(ch, v);
                }
            }
        }
        buffers_.mesh_bits.enable_buffer_write();
        buffers_.mesh_bits.c_bits().write_data(device);
        break;
    }
    case OpenVolumeMesh::EntityType::HalfEdge:
    {
        buffers_.mesh_bits.disable_buffer_write();
        buffers_.mesh_bits.c_bits().write_all_bits(device, false);
        for (OVM::HEH heh : mesh().halfedges()) {
            bool v = prop_vis_.prop<OVM::Entity::HalfEdge>().settings_->is_visible(heh.idx());
            if (v) {
                for (OVM::CH ch : mesh().halfedge_cells(heh)) {
                    buffers_.mesh_bits.set_cell_bit(ch, v);
                }
            }
        }
        buffers_.mesh_bits.enable_buffer_write();
        buffers_.mesh_bits.c_bits().write_data(device);
        break;
    }
    case OpenVolumeMesh::EntityType::Face:
    {
        buffers_.mesh_bits.disable_buffer_write();
        buffers_.mesh_bits.c_bits().write_all_bits(device, false);
        for (OVM::FH fh : mesh().faces()) {
            bool v = prop_vis_.prop<OVM::Entity::Face>().settings_->is_visible(fh.idx());
            if (v) {
                for (OVM::CH ch : mesh().face_cells(fh)) {
                    buffers_.mesh_bits.set_cell_bit(ch, v);
                }
            }
        }
        buffers_.mesh_bits.enable_buffer_write();
        buffers_.mesh_bits.c_bits().write_data(device);
        break;
    }
    case OpenVolumeMesh::EntityType::HalfFace:
    {
        buffers_.mesh_bits.disable_buffer_write();
        buffers_.mesh_bits.c_bits().write_all_bits(device, false);
        for (OVM::HFH hfh : mesh().halffaces()) {
            bool v = prop_vis_.prop<OVM::Entity::HalfFace>().settings_->is_visible(hfh.idx());
            if (v) {
                OVM::CH ch = mesh().incident_cell(hfh);
                buffers_.mesh_bits.set_cell_bit(ch, v);
                ch = mesh().incident_cell(hfh.opposite_handle());
                buffers_.mesh_bits.set_cell_bit(ch, v);
            }
        }
        buffers_.mesh_bits.enable_buffer_write();
        buffers_.mesh_bits.c_bits().write_data(device);
        break;
    }
    case OpenVolumeMesh::EntityType::Cell:
    {
        buffers_.mesh_bits.disable_buffer_write();
        for (OVM::CH ch : mesh().cells()) {
            buffers_.mesh_bits.set_cell_bit(ch, prop_vis_.prop<OVM::Entity::Cell>().settings_->is_visible(ch.idx()));
        }
        buffers_.mesh_bits.enable_buffer_write();
        buffers_.mesh_bits.c_bits().write_data(device);
        break;
    }
    default: break;
    }
}

void OpenVolumeMeshObject::draw_selected_ui()
{
    const auto& render_context = scene()->app()->render_context();
    const auto& device = render_context.device;

    if (ImGui::BeginTabBar("##xx"))
    {
        pick_mode_ = PickMode::PROP_VIS;

        //----------------
        // Prop Vis
        //----------------
        if (ImGui::BeginTabItem(ICON_FA_EYE_DROPPER))
        {
            if (ImGui::BeginMenu("Select Property")) {
                if (auto p = prop_vis_.draw_property_selection_menu_ui(mesh())) {
                    visualize_property(p->name, p->entity_type, p->type_name);
                }
                ImGui::EndMenu();
            }
            prop_vis_.draw_property_visualization_settings_menu_ui(renderers_);

            ImGui::EndTabItem();
        } else {
            ImGui::SetItemTooltip("Propery Visualization");
        }
        
        //----------------
        // See Mesh Props
        //----------------
        if (mesh().n_persistent_props<OVM::Entity::Mesh>() && ImGui::BeginTabItem(ICON_FA_GLOBE))
        {
            prop_vis_.draw_mesh_properties_ui(mesh());
            ImGui::EndTabItem();
        } else {
            ImGui::SetItemTooltip("Mesh Properties");
        }

        //----------------
        // Calculate Props
        //----------------
        if (ImGui::BeginTabItem(ICON_FA_CALCULATOR))
        {
            if (mesh().n_vertices()>0 && ImGui::BeginMenu("Vertices")){
                if (ImGui::MenuItem("Vertex Index")) {
                    add_entity_index_prop<OpenVolumeMesh::Entity::Vertex>(mesh());
                }
                if (ImGui::MenuItem("Vertex Valence")) {
                    add_vertex_valence_prop(mesh());
                }
                ImGui::EndMenu();
            }
            if (mesh().n_edges()>0 && ImGui::BeginMenu("Edges")){
                if (ImGui::MenuItem("Edge Index")) {
                    add_entity_index_prop<OpenVolumeMesh::Entity::Edge>(mesh());
                }
                if (ImGui::MenuItem("Edge Valence")) {
                    add_edge_valence_prop(mesh());
                }
                ImGui::EndMenu();
            }
            if (mesh().n_halfedges()>0 && ImGui::BeginMenu("Halfedges")){
                if (ImGui::MenuItem("Halfedge Index")) {
                    add_entity_index_prop<OpenVolumeMesh::Entity::HalfEdge>(mesh());
                }
                ImGui::EndMenu();
            }
            if (mesh().n_faces()>0 && ImGui::BeginMenu("Faces")){
                if (ImGui::MenuItem("Face Index")) {
                    add_entity_index_prop<OpenVolumeMesh::Entity::Face>(mesh());
                }
                ImGui::EndMenu();
            }
            if (mesh().n_halffaces()>0 && ImGui::BeginMenu("Halffaces")){
                if (ImGui::MenuItem("Halfface Index")) {
                    add_entity_index_prop<OpenVolumeMesh::Entity::HalfFace>(mesh());
                }
                if (ImGui::MenuItem("Halfface Boundary")) {
                    auto p = mesh().request_halfface_property<bool>("AxoPlotl::Boundary");
                    mesh().set_persistent(p);
                    for (OVM::HFH hfh : mesh().halffaces()) {
                        p[hfh] = mesh().is_boundary(hfh);
                    }
                }
                ImGui::EndMenu();
            }
            if (mesh().n_cells()>0 && ImGui::BeginMenu("Cells")) {
                if (ImGui::MenuItem("Cell Index")) {
                    add_entity_index_prop<OpenVolumeMesh::Entity::Cell>(mesh());
                }
                ImGui::EndMenu();
            }
            ImGui::EndTabItem();
        } else {
            ImGui::SetItemTooltip("Compute Properties");
        }

        //----------------
        // Mesh Regions
        //----------------
        if ((mesh().n_cells()>0lu) && ImGui::BeginTabItem(ICON_FA_SHAPES))
        {
            pick_mode_ = PickMode::MINECRAFT;

            // Save/Load Options
            if (ImGui::Button(ICON_FA_FILE_EXPORT)) {
                IGFD::FileDialogConfig config;
                config.path = "/";
                ImGuiFileDialog::Instance()->openDialog(
                    "SaveRegionDialogKey", "Choose File",
                    "files (*.json){.json}",
                    config);
            }
            ImGui::SetItemTooltip("Save");
            ImGui::SameLine();
            if (ImGui::Button(ICON_FA_FILE_IMPORT)) {
                IGFD::FileDialogConfig config;
                config.path = "/";
                ImGuiFileDialog::Instance()->openDialog(
                    "LoadRegionDialogKey", "Choose File",
                    "files (*.json){.json}",
                    config);
            }
            ImGui::SetItemTooltip("Load");

            // Display #Active Cells
            auto& bits = buffers_.mesh_bits.c_bits();
            ImGui::Text("Cells in Region: %zu/%zu", bits.popcount(), bits.num_bits());

            if (prop_vis_.has_prop_selected() && ImGui::Button("Set from Selected Prop")) {
                set_mesh_region_from_selected_prop();
                renderers_.cell_renderer().enabled() = true;
            }

            // Choose Add/Subtract Mode
            static const char* modes[]{ICON_FA_EXPAND " Grow Region",ICON_FA_COMPRESS " Shrink Region"};
            int mode = static_cast<int>(minecraft_state_.mode);
            if (ImGui::Combo("Click Mode", &mode, modes, 2)) {
                minecraft_state_.mode = static_cast<MinecraftState::Mode>(mode);
            }

            // Set individual Bits
            {
                if (ImGui::InputInt("Cell Index", &minecraft_state_.cell_index)) {
                    minecraft_state_.cell_index = std::clamp<uint32_t>(minecraft_state_.cell_index, 0u, mesh().n_cells());
                }
                ImGui::SameLine();
                bool cell_bit = buffers_.mesh_bits.c_bits().read_bit(minecraft_state_.cell_index);
                if (ImGui::Checkbox("Bit", &cell_bit)) {
                    buffers_.mesh_bits.enable_buffer_write();
                    buffers_.mesh_bits.c_bits().write_bit(device, minecraft_state_.cell_index, cell_bit);
                }
            }
            ImGui::Separator();

            if (minecraft_state_.mode == MinecraftState::Mode::ADD && ImGui::Button("Grow k-Ring"))
            {
                // Grow Region
                bits.disable_buffer_write();
                int k = std::max(minecraft_state_.k_ring, 1);
                auto frontier = mesh().create_private_cell_property<bool>("", false);
                for (OVM::CH ch : mesh().cells()) {
                    frontier[ch] = bits.read_bit(ch.uidx());
                }
                while (k > 0) {
                    auto next_frontier = mesh().create_private_cell_property<bool>("", false);
                    for (OVM::CH ch : mesh().cells()) {
                        if (frontier[ch]) {
                            for (OVM::CH ch2 : mesh().cell_cells(ch)) {
                                if (!bits.read_bit(ch2.uidx())) {
                                    bits.write_bit(render_context.device, ch2.uidx(), true);
                                    next_frontier[ch2] = true;
                                }
                            }
                        }
                    }
                    frontier = std::move(next_frontier);
                    --k;
                }
                bits.enable_buffer_write();
                bits.write_data(render_context.device);
            } else if (minecraft_state_.mode == MinecraftState::Mode::SUB && ImGui::Button("Shrink k-Ring")) {
                // Shrink Region
                bits.disable_buffer_write();
                int k = std::clamp(minecraft_state_.k_ring, 1, 5);
                while (k > 0) {
                    std::vector<OVM::CH> to_remove;
                    for (OVM::CH ch : mesh().cells()) {
                        if (!bits.read_bit(ch.uidx())) {continue;} // already eroded
                        bool boundary = mesh().is_boundary(ch);
                        // Check whether any neighboring cell is eroded.
                        if (!boundary) {
                            for (OVM::CH ch2 : mesh().cell_cells(ch)) {
                                if (!bits.read_bit(ch2.uidx())) {
                                    boundary = true;
                                    break;
                                }
                            }
                        }
                        if (boundary) {to_remove.push_back(ch);}
                    }
                    // Apply removals
                    for (OVM::CH ch : to_remove) {
                        bits.write_bit(render_context.device, ch.uidx(), false);
                    }
                    --k;
                }
                bits.enable_buffer_write();
                bits.write_data(render_context.device);
            }
            ImGui::SameLine();
            if (ImGui::InputInt("k", &minecraft_state_.k_ring)) {
                minecraft_state_.k_ring = std::max(minecraft_state_.k_ring, 1);
            }
            ImGui::Separator();
            if (ImGui::Button("Invert")) {
                bits.invert_all_bits(render_context.device);
            }
            ImGui::SameLine();
            if (ImGui::Button("Reset")) {
                bits.write_all_bits(render_context.device, true);
            }

            ImGui::EndTabItem();
        } else {
            ImGui::SetItemTooltip("Region");
        }

        ImGui::EndTabBar();
    }

    if (ImGuiFileDialog::Instance()->display("LoadRegionDialogKey")) {
        if (ImGuiFileDialog::Instance()->isOk()) { // action if OK
            std::filesystem::path filepath = ImGuiFileDialog::Instance()->getFilePathName();
            buffers_.mesh_bits.enable_buffer_write();
            buffers_.mesh_bits.c_bits().load_from_file(filepath, false);
            buffers_.mesh_bits.c_bits().write_data(device);
        }
        ImGuiFileDialog::Instance()->close();
    }
    if (ImGuiFileDialog::Instance()->display("SaveRegionDialogKey")) {
        if (ImGuiFileDialog::Instance()->isOk()) { // action if OK
            std::filesystem::path filepath = ImGuiFileDialog::Instance()->getFilePathName();
            buffers_.mesh_bits.c_bits().save_to_file(filepath);
        }
        ImGuiFileDialog::Instance()->close();
    }
}

void OpenVolumeMeshObject::init()
{
    on_mesh_update();
    renderers_.entity_renderer<OVM::Entity::Vertex>().enabled() = false;
    renderers_.entity_renderer<OVM::Entity::Edge>().enabled() = false;
    renderers_.entity_renderer<OVM::Entity::Face>().enabled() = false;
    renderers_.entity_renderer<OVM::Entity::Cell>().enabled() = false;
    if (mesh().n_cells() > 0) {
        renderers_.entity_renderer<OVM::Entity::Cell>().enabled() = true;
    } else if (mesh().n_faces() > 0) {
        renderers_.entity_renderer<OVM::Entity::Face>().enabled() = true;
        renderers_.entity_renderer<OVM::Entity::Edge>().enabled() = true;
    } else if (mesh().n_edges() > 0) {
        renderers_.entity_renderer<OVM::Entity::Edge>().enabled() = true;
        renderers_.entity_renderer<OVM::Entity::Vertex>().enabled() = true;
    } else if (mesh().n_vertices() > 0) {
        renderers_.entity_renderer<OVM::Entity::Vertex>().enabled() = true;
    }
}

void  OpenVolumeMeshObject::on_mesh_update()
{
    const auto& render_context = scene()->app()->render_context();
    const wgpu::Device& device = render_context.device;
    if (!device) {return;}
    buffers_.create_buffers(device);
    renderers_.init(id(), buffers_, render_context);
}

void OpenVolumeMeshObject::cleanup()
{
    renderers_.cleanup();
}

void OpenVolumeMeshObject::render(
    wgpu::RenderPassEncoder _render_pass, const ViewSize &_view_size,
    const Mat4x4& _view,
    const Mat4x4& _proj)
{
    if (deleted() || !visible()) {return;}

    const auto& modelview = _view * transform_;
    const auto& mvp = MVP{
        .model = transform_,
        .view = _view,
        .proj = _proj
    };
    const auto& mvp_mat = _proj * modelview;

    renderers_.set_directional_light(scene()->directional_light);
    renderers_.render(_render_pass, mvp, _view_size, scene()->app()->picked_pixel().entity);
}

void OpenVolumeMeshObject::draw_viewport_ui()
{

    //--------------
    // Pick Popup
    //--------------
    const auto& picked_pixel = scene()->app()->picked_pixel();
    if (picked_pixel.entity.object_id == id() && begin_popup()) {
        const auto& device = scene()->app()->render_context().device;

        if (pick_mode_ == PickMode::PROP_VIS) {
            prop_vis_.draw_picked_properties_ui(mesh(), picked_pixel);

            // Zoom to the picked entity
            if (ImGui::Button(ICON_FA_MAGNIFYING_GLASS)) {
                zoom_to_entity(picked_pixel.entity.entity_type, picked_pixel.entity.entity_index);
            }
        }
        ImGui::EndPopup();
    }
}

void OpenVolumeMeshObject::zoom_to_entity(Picker::EntityType _type, uint32_t _index) const
{
    std::vector<OVMVec3> pts;
    switch (_type) {
    case internal::Picker::EntityType::VERTEX: {
        pts.push_back(mesh().point(OVM::VH(_index)));
        break;
    }
    case internal::Picker::EntityType::HALFEDGE: {
        pts.push_back(mesh().point(mesh().from_vertex_handle(OVM::HEH(_index))));
        pts.push_back(mesh().point(mesh().to_vertex_handle(OVM::HEH(_index))));
        break;
    }
    case internal::Picker::EntityType::HALFFACE: {
        for (OVM::VH vh : mesh().halfface_vertices(OVM::HFH(_index))) {
            pts.push_back(mesh().point(vh));
        }
        break;
    }
    case internal::Picker::EntityType::CELL: {
        for (OVM::VH vh : mesh().cell_vertices(OVM::CH(_index))) {
            pts.push_back(mesh().point(vh));
        }
        break;
    }
    default:
        return;
    }
    BoundingBox bbox;
    for (const auto& p : pts) {
        bbox.expand_with_point(transform_ * Vec4(p[0],p[1],p[2],1));
    }
    scene_->zoom_to_box(bbox);
}

bool OpenVolumeMeshObject::visualize_property(
    const std::string& _property_name,
    std::optional<OVM::EntityType> _entity_type,
    std::optional<std::string> _type_name)
{
    const auto& render_context = scene_->app()->render_context();
    return prop_vis_.visualize_property(
        id(), mesh(), buffers_, render_context, renderers_,
        _property_name, _entity_type, _type_name);
}

void OpenVolumeMeshObject::visualize_like(const OpenVolumeMeshObject& _obj)
{
    for (const auto& prop : _obj.prop_vis_.visualized_props()) {
        visualize_property(
            prop->name(),
            prop->entity_type(),
            prop->typeNameWrapper());
    }
    renderers_.configure_like(_obj.renderers_);
}

void OpenVolumeMeshObject::recompute_bounding_box()
{
    bbox_.reset();
    for (const auto& p0 : mesh().vertex_positions()) {
        Vec3 p = transform_ * Vec4(p0[0],p0[1],p0[2],1);
        bbox_.expand_with_point(p);
    }
}

}
