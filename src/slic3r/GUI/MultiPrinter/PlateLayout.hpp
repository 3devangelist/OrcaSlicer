#pragma once

// [multi-printer] Plates of different printers shown at the same time (fork 3devangelist/OrcaSlicer,
// see fork/DESIGN.md).
//
// Owner's decision (2026-11-09): one row per printer, like PrusaSlicer 3.0 lays out beds with different
// configs (Biz/Scene/BedPlacement.cpp there). Plates that use the same printer are side by side in one
// row; each row is as deep as its bed, and each plate has its own bed shape and size. When every plate
// uses the same printer, upstream's square grid is kept, so nothing changes for one-printer projects.
//
// PartPlateList asks this module for each plate's position (compute_shape_position) and bed
// (set_shapes, create_plate, update_all_plates_pos_and_size); upstream code does the rest.

#include "libslic3r/Point.hpp"

#include <optional>
#include <vector>

namespace Slic3r {

class Model;

namespace GUI {

class PartPlate;
class PartPlateList;

namespace MultiPrinterGui {

// A plate's own bed, as PartPlate::set_shape and set_pos_and_size take it (shape not yet moved to the
// plate's position).
struct PlateGeometry
{
    Pointfs              shape;
    Pointfs              exclude_area;
    std::vector<Pointfs> extruder_areas;
    std::vector<double>  extruder_heights;
    int                  width  = 0;
    int                  depth  = 0;
    double               height = 0.;
};

// True when the feature is on and the plates use two or more printers.
bool layout_active(PartPlateList& plates);

// False when a plate's bed is wider or deeper than the first plate's: upstream's grid, sized for the first
// plate's printer, then has no room for that plate's objects, so a project is saved with the rows instead.
bool grid_holds_every_plate(PartPlateList& plates);

// Where plate `index` goes. `index` may be the plate count: a plate about to be added from the current
// plate (same printer). Empty when the layout is not active (upstream's grid applies).
std::optional<Vec2d> layout_position(PartPlateList& plates, int index);

// Where the area for objects outside the plates goes: under the last row.
std::optional<Vec2d> layout_unprintable_position(PartPlateList& plates);

// The bed of plate `index` (same rule for `index` as layout_position).
std::optional<PlateGeometry> layout_geometry(PartPlateList& plates, int index);

// True once each time the plates' printers, beds or order changed since the previous call.
bool layout_changed(PartPlateList& plates);

// True while the plates are laid out on upstream's grid for a file and back (suspend_plate_layout):
// a temporary move, so nothing that belongs to the plates (wipe tower positions) may be reset.
bool layout_is_temporary();

// Owner's idea (2026-11-11): before the beds change (a printer chosen for a plate, a plate's machine
// changed), note where every object sits on its plate; afterwards, put back any that left that spot.
// Plates can move and resize more than once in between, and an object that went with its plate and back
// must end where it was. Only the selected plate, when its bed changed (it got another printer), keeps
// upstream's behaviour: its objects are centred on the new bed.
struct ObjectPlacement
{
    int              object   = 0;
    int              instance = 0;
    const PartPlate* plate    = nullptr;
    Vec2d            on_plate;   // offset from the plate's origin
    Vec2d            plate_size; // the plate's bed
    Vec3d            offset;     // where the instance was
};

// Empty when objects do not follow their plates (feature off, or a file with the rows being opened).
std::vector<ObjectPlacement> note_object_placements(PartPlateList& plates, const Model& model);

// Puts the objects back (see ObjectPlacement). True when any of them is not where it was before: the 3D
// view must reload its objects, or it keeps drawing them where they were in between.
bool keep_object_placements(PartPlateList& plates, Model& model, const std::vector<ObjectPlacement>& placements);

} // namespace MultiPrinterGui
} // namespace GUI
} // namespace Slic3r
