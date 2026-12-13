#include "xCommon.h"
#include "zForceFieldEffect.h"

#include "xCam.h"
#include "xEnt.h"
#include "xIM.h"
#include "xModel.h"
#include "xModelWarp.h"
#include "xParticleBatch.h"
#include "xRand.h"
#include "xRenderState.h"
#include "xSpacePartitionTree.h"
#include "xString.h"
#include "xstransvc.h"
#include "iTime.h"
#include "zGlobals.h"
#include "zHashes.h"
#include "zNPCProjectileGrubFX.h"
#include "zParticleCustom.h"
#include "zPlayer.h"
#include "zRenderState.h"

#include <stdlib.h>
#include <string.h>

#define MAX_FORCE_FIELDS 9 // GUESSED NAME

namespace {

    namespace tweak {

        xTWEAKABLE S32 mesh_rows = 16;
        xTWEAKABLE S32 mesh_columns = 15;
        xTWEAKABLE F32 wave_decay = 5.0f;
        xTWEAKABLE F32 wave_speed = 15.0f;
        xTWEAKABLE F32 wave_clamp = 0.5f;
        xTWEAKABLE F32 framerate_blend = 10.0f;
        xTWEAKABLE F32 initial_stablize_force = 0.5f;
        xTWEAKABLE F32 ripple_time = 0.3f;
        xTWEAKABLE F32 ripple_force = 0.2f;
        xTWEAKABLE F32 strength_to_ripple = 0.5f;
        xTWEAKABLE F32 fade_time = 0.3f;

        namespace color {

            xTWEAKABLE xFColor default_color = { 0.0f, 1.0f, 0.97f, 1.0f };
            xTWEAKABLE xFColor mid_color = { 1.0f, 0.92f, 0.21f, 1.0f };
            xTWEAKABLE xFColor weak_color = { 1.0f, 0.26f, 0.0f, 0.5f };
            xTWEAKABLE F32 strength_to_flicker = 0.35f;
            xTWEAKABLE F32 max_flicker_time = 2.0f;
            xTWEAKABLE F32 min_flicker_time = 0.0f;
            xTWEAKABLE F32 transition_time = 0.3f;

        } // namespace color

        namespace energy {

            xTWEAKABLE S32 wrap_u = 4;
            xTWEAKABLE S32 wrap_v = 3;
            xTWEAKABLE U32 texture = HASH_energyCloud_white;
            xTWEAKABLE F32 height_glow = -50.0f;
            xTWEAKABLE F32 spin_speed = 0.5f;

        } // namespace energy

        namespace spark {

            F32 lifetime = 0.25f;
            F32 life_rand = 0.1f;
            F32 size_min = 0.02f;
            F32 size_rand = 0.1f;
            F32 velocity = 3.0f;
            F32 velocity_rand = 5.0f;
            F32 glint_length_min = 0.0f;
            F32 glint_length_rand = 0.5f;
            F32 gravity = 10.0f;
            S32 fraction = 4;

        } // namespace spark

    } // namespace tweak

    using namespace tweak;

    zForceFieldEffect FFEList[MAX_FORCE_FIELDS];
    RwRaster* energy_raster;
    S32 sparkSystemID = -1;
    S32 glintSystemID = -1;
    S32 electricSystemID = -1;
    const zNPCProjectileGrubArc::ArcConfig sNPCProjectileGrubArcShieldBreakConfig = {
        0.75f, 1.25f, 0.4f, 0.75f, 20.0f, 0.24f, false, false
    };

    void unit_sphere_size(S32& verts_size, S32& indices_size, S32 rows, S32 cols)
    {
        verts_size = (rows - 1) * cols + 2;
        indices_size = (cols + 1) * (rows * 2) - 1;
    }

    void apply_uv_matrix(xVec2* ouv, const xVec2* iuv, S32 size, const xMat4x3& uvmat)
    {
        F32 rx = uvmat.right.x, ry = uvmat.right.y, ux = uvmat.up.x, uy = uvmat.up.y, px = uvmat.pos.x,
            py = uvmat.pos.y;
        xVec2* end_ouv = ouv + size;
        for (; ouv != end_ouv; ouv++, iuv++) {
            F32 x = iuv->x, y = iuv->y;
            ouv->x = px + (rx * x + ux * y);
            ouv->y = py + (ry * x + uy * y);
        }
    }

    void scroll_v(xVec2* ouv, const xVec2* iuv, S32 size, F32 uoffset)
    {
        xVec2* end_ouv = ouv + size;
        for (; ouv != end_ouv; ouv++, iuv++) {
            ouv->x = iuv->x;
            ouv->y = iuv->y + uoffset;
        }
    }

    void unit_sphere_calc_indices(U16* indices, S32 rows, S32 cols)
    {
        S32 i, j;
        U16* index = indices;
        S32 start;
        S32 cap_full_strips = (cols - 1) / 3;
        S32 cap_remaining = cols - cap_full_strips * 3;
        S32 bottom;
        for (j = 0; j < cols; j++) {
            *index++ = 0;
            *index++ = j + 1;
        }
        *index++ = 0;
        *index++ = 1;
        start = 1;
        for (i = 1; i < rows - 1; i++) {
            for (j = 0; j < cols; j++) {
                *index++ = start + j;
                *index++ = start + j + cols;
            }
            *index++ = start;
            *index++ = start + cols;
            start += cols;
        }
        bottom = start + cols;
        for (j = 0; j < cols; j++) {
            *index++ = start + j;
            *index++ = bottom;
        }
        *index++ = bottom - cols;
    }

} // namespace

S32 zForceFieldEffect::GetSparkSystemID()
{
    return sparkSystemID;
}

S32 zForceFieldEffect::GetGlintSystemID()
{
    return glintSystemID;
}

void zForceFieldEffect::nearest_point_on_shield(xVec3& dest, const xVec3& source)
{
    F32 yOffset = midHeight / 2.0f;
    if (source.y > yOffset || source.y < -yOffset) {
        if (source.y < 0.0f) {
            yOffset = -yOffset;
        }
        dest = source;
        dest.y -= yOffset;
        dest.safe_normalize(xVec3::m_UnitAxisX);
        dest.y += yOffset;
    } else {
        xVec2 dir;
        dir.assign(source.x, source.z);
        xVec2 safeVec = { 1.0f, 0.0f };
        dir.safe_normalize(safeVec);
        dest.assign(dir.x, source.y, dir.y);
    }
}

void zForceFieldEffect::unit_sphere_calc_vertices(xVec3* verts, S32 rows, S32 cols)
{
    midRows = (S32)(midHeight * rows / (4.0f - midHeight));

    if (midHeight && ((rows - midRows) & 1)) midRows++;
    sphereRows = (rows - midRows) / 2;

    F32 heightStep = midHeight / midRows;
    F32 yoffset = 0.5f * midHeight;
    F32 drow = M_PI / (sphereRows * 2);
    F32 dcol = 2 * M_PI / cols;
    xMat3x3 drow_mat, dcol_mat;
    xMat3x3RotX(&drow_mat, drow);
    xMat3x3RotY(&dcol_mat, -dcol);

    xVec3* v = verts;
    xVec3 row_dir = { 0.0f, 1.0f, 0.0f };
    *v = row_dir;
    v++->y += yoffset;
    for (S32 i = 1; i < rows; i++) {
        if (i < sphereRows || i >= rows - sphereRows) {
            xMat3x3RMulVec(&row_dir, &drow_mat, &row_dir);
        } else {
            if (i == sphereRows)
                row_dir.assign(0.0f, 0.0f, 1.0f);
            yoffset -= heightStep;
        }

        xVec3 col_dir = row_dir;
        col_dir.y += yoffset;
        *v++ = col_dir;
        for (S32 j = 1; j < cols; j++) {
            xMat3x3RMulVec(&col_dir, &dcol_mat, &col_dir);
            *v++ = col_dir;
        }
    }

    v++->assign(0.0f, -1.0f + yoffset, 0.0f);
}

void zForceFieldEffect::refresh_energy_uv()
{
    xVec2* uv_buffer = (xVec2*)xMEMPUSHTEMP(mesh.verts_size * sizeof(xVec2));
    F32 halfHeight = 0.5f * midHeight;
    xVec3* vertNormals = (xVec3*)xMEMPUSHTEMP(mesh.verts_size * sizeof(xVec3));
    memcpy(vertNormals, mesh.verts, mesh.verts_size * sizeof(xVec3));
    xVec3* nEnd = vertNormals + mesh.verts_size;
    for (xVec3* nPtr = vertNormals; nPtr < nEnd; nPtr++) {
        if (nPtr->y > halfHeight)
            nPtr->y -= halfHeight;
        else if (nPtr->y < -halfHeight)
            nPtr->y += halfHeight;
        else
            nPtr->y = 0.0f;
    }

    xModelWarpSphereMapUVsByNormals(uv_buffer, mesh.verts_size, vertNormals);

    // BUG: tests wrap_u twice
    if (energy::wrap_u != 1 || energy::wrap_u != 1) {
        xMat4x3 uvmat = g_I3;
        uvmat.right.x = energy::wrap_u;
        uvmat.up.y = energy::wrap_v;
        apply_uv_matrix(uv_buffer, uv_buffer, mesh.verts_size, uvmat);
    }

    const U16* index = mesh.strip_indices;
    const U16* end_index = index + mesh.strip_indices_size;
    xVec2* strip_uv = mesh.energy_uv;
    for (; index != end_index; ++index, ++strip_uv)
        *strip_uv = uv_buffer[*index];
    xMEMPOPTEMP(vertNormals);
    xMEMPOPTEMP(uv_buffer);
}

void zForceFieldEffect::refresh_refract_color()
{
    xColor* refract_color = mesh.refract_color, *end_refract_color = refract_color + mesh.strip_indices_size;
    for (; refract_color != end_refract_color; refract_color++)
        *refract_color = g_WHITE;
}

void zForceFieldEffect::refresh_cell_width_scale()
{
    F32 dang = M_PI / (sphereRows * 2), ang = dang;
    F32* scale = mesh.cell_width_scale;
    for (S32 i = 0; i < mesh_rows - 1; i++) {
        F32 circum;
        if (i < sphereRows || i >= mesh_rows - sphereRows) {
            F32 radius = isin(ang);
            circum = 2 * M_PI * radius;
            ang += dang;
        } else {
            circum = 2 * M_PI;
        }
        F32 cell_width = circum * (1.0f / mesh_columns);
        *scale++ = 1.0f / cell_width;
    }
}

void zForceFieldEffect::create_sphere_mesh()
{
    S32 heightmap_size = (mesh_rows - 1) * mesh_columns;
    unit_sphere_size(mesh.verts_size, mesh.strip_indices_size, mesh_rows, mesh_columns);

    mesh.verts = (xVec3*)xMEMALLOC(mesh.verts_size * sizeof(xVec3), 0);
    mesh.strip_indices = (U16*)xMEMALLOC(mesh.strip_indices_size * sizeof(U16), 0);
    mesh.full_heightmap[0] = (F32*)xMEMALLOC((heightmap_size + 2) * sizeof(F32), 0);
    mesh.full_heightmap[1] = (F32*)xMEMALLOC((heightmap_size + 2) * sizeof(F32), 0);
    mesh.energy_uv = (xVec2*)xMEMALLOC(mesh.strip_indices_size * sizeof(xVec2), 0);
    mesh.refract_color = (xColor*)xMEMALLOC(mesh.strip_indices_size * sizeof(xColor), 0);
    mesh.cell_width_scale = (F32*)xMEMALLOC((mesh_rows - 1) * sizeof(F32), 0);

    unit_sphere_calc_vertices(mesh.verts, mesh_rows, mesh_columns);
    unit_sphere_calc_indices(mesh.strip_indices, mesh_rows, mesh_columns);
    memset(mesh.full_heightmap[0], 0, (heightmap_size + 2) * sizeof(F32));
    memset(mesh.full_heightmap[1], 0, (heightmap_size + 2) * sizeof(F32));
    mesh.heightmap[0] = mesh.full_heightmap[0] + 1;
    mesh.heightmap[1] = mesh.full_heightmap[1] + 1;
    mesh.active_heightmap = 0;
    refresh_energy_uv();
    refresh_refract_color();
    refresh_cell_width_scale();
}

void zForceFieldEffect::load_energy_raster()
{
    RwTexture* texture = !energy::texture ? NULL : (RwTexture*)xSTFindAsset(energy::texture);
    energy_raster = !texture ? NULL : RwTextureGetRaster(texture);
}

// GUESSED NAME
#define WAVE_STEP(sum)                          \
    val = d * (A * (sum) + B * *M0 - *M1);      \
    *M1 = val

void zForceFieldEffect::animate_heightmap(F32 dt)
{
    S32 rows = mesh_rows - 1;
    S32 cols = mesh_columns;
    F32 d = xexp(-wave_decay * dt);

    F32 c = wave_speed;
    F32 Anew = c * dt * (c * dt);
    F32 Adelta = Aold - Anew;
    xDampSpring(Adelta, Avel, dt, framerate_blend);
    F32 A = Adelta + Anew;

    if (A > 0.5f)
        A = 0.5f;
    Aold = A;

    F32 B = 2.0f - 4.0f * A;
    const F32* M0 = mesh.heightmap[mesh.active_heightmap];
    F32* M1 = mesh.heightmap[mesh.active_heightmap ^ 1];
    F32* rowend_M1;
    const F32* L0, *R0, *U0, *D0;
    F32 val;
    F32 min_val = -wave_clamp;
    F32 max_val = wave_clamp;
    D0 = M0 + cols;
    L0 = M0 + (cols - 1);
    R0 = M0 + 1;
    WAVE_STEP(*D0 + *L0 + *R0);
    M1++; L0 = M0; M0++; R0++; D0++;
    rowend_M1 = M1 + (cols - 2);
    while (M1 < rowend_M1) {
        WAVE_STEP(*D0 + *L0 + *R0);
        M1++; M0++; D0++; L0++; R0++;
    }
    R0 = M0 - (cols - 1);
    WAVE_STEP(*D0 + *L0 + *R0);
    M1++;
    M0++;
    U0 = M0 - cols;
    const F32* end_M1 = M1 + (rows - 2) * cols;
    D0++;
    while (M1 < end_M1) {
        L0 = M0 + (cols - 1);
        R0 = M0 + 1;
        WAVE_STEP(*U0 + *D0 + *L0 + *R0);
        M1++; L0 = M0; M0++; R0++; U0++; D0++;
        rowend_M1 = M1 + (cols - 2);
        while (M1 < rowend_M1) {
            WAVE_STEP(*U0 + *D0 + *L0 + *R0);
            M1++; M0++; U0++; L0++; R0++; D0++;
        }

        R0 = M0 - (cols - 1);
        WAVE_STEP(*U0 + *D0 + *L0 + *R0);
        M1++; M0++; U0++; D0++;
    }

    L0 = M0 + (cols - 1);
    R0 = M0 + 1;
    WAVE_STEP(*U0 + *L0 + *R0);
    M1++; L0 = M0; M0++; R0++; U0++;
    rowend_M1 = M1 + (cols - 2);
    while (M1 < rowend_M1) {
        WAVE_STEP(*U0 + *L0 + *R0);
        M1++; M0++; U0++; L0++; R0++;
    }

    R0 = M0 - (cols - 1);
    WAVE_STEP(*U0 + *L0 + *R0);

    mesh.active_heightmap ^= 1;
}

void zForceFieldEffect::copy_buffers(xIMLockContext& energy_lock, const xVec3* verts, const xColor* colors)
{
    const U16* indices = mesh.strip_indices;
    S32 indices_size = mesh.strip_indices_size;
    xVec3* lock_pos = energy_lock.pos;
    xColor* lock_color = energy_lock.color;
    for (S32 i = 0; i < indices_size; i++) {
        S32 index = indices[i];
        *lock_pos++ = verts[index];
        *(U32*)lock_color++ = *(const U32*)&colors[index];
    }
}

void zForceFieldEffect::nearest_surface_point(xVec2& loc2, const xVec3& dir)
{
    F32 Nx = dir.x, Ny = dir.y, Nz = dir.z;

    F32 yaw = xatan2(-Nx, Nz);
    loc2.x = mesh_columns / (2 * M_PI) * yaw;
    if (loc2.x < 0.0f) {
        loc2.x += mesh_columns;
    }

    F32 halfHeight = 0.5f * midHeight;
    if (Ny + halfHeight < midHeight && Ny + halfHeight >= 0.0f) {
        loc2.y = 0.5f * (mesh_rows + -Ny * midRows / halfHeight);
    } else if (Ny > 0.0f) {
        F32 pitch = -xasin(Ny - halfHeight);
        loc2.y = (M_PI_2 + pitch) * (2.0f * sphereRows / M_PI) - 1.0f;
    } else {
        F32 pitch = -xasin(Ny + halfHeight);
        loc2.y = midRows + ((M_PI_2 + pitch) * (2.0f * sphereRows / M_PI) - 1.0f);
    }
}

void zForceFieldEffect::impact_surface(const xVec2& grid_center, const xVec3& dir, F32 radius, F32 mag, bool depress)
{
    S32 rows = mesh_rows - 1, cols = mesh_columns;
    F32 ry = radius;
    S32 lower_iy = (S32)std::floorf(grid_center.y - ry) - 1;
    S32 upper_iy = (S32)std::ceilf(grid_center.y + ry);
    S32 lower_ix, upper_ix;

    if (lower_iy < 0 || upper_iy >= rows) {
        lower_iy = CLAMP(lower_iy, 0, rows - 1);
        upper_iy = CLAMP(upper_iy, 0, rows - 1);
        lower_ix = 0;
        upper_ix = cols - 1;
    } else {
        F32 cell_width_scale = MAX(mesh.cell_width_scale[lower_iy], mesh.cell_width_scale[upper_iy]);
        F32 rx = radius * cell_width_scale;
        lower_ix = (S32)std::floorf(grid_center.x - rx);
        upper_ix = (S32)std::ceilf(grid_center.x + rx);
        if (lower_ix < 0) {
            S32 xshift = -(lower_ix - (cols - 1)) / cols * cols;
            lower_ix += xshift;
            upper_ix += xshift;
        }
    }

    F32 Cx = dir.x, Cy = dir.y, Cz = dir.z;
    const xVec3* verts = mesh.verts + 1;
    F32* hmap = mesh.heightmap[mesh.active_heightmap];
    F32 r2 = radius * radius;
    F32 ir2 = 1.0f / r2;
    for (S32 iy = lower_iy; iy <= upper_iy; iy++) {
        S32 gy = iy * cols;
        const xVec3* row_verts = verts + gy;
        F32* row_hmap = hmap + gy;
        for (S32 ix = lower_ix; ix <= upper_ix; ix++) {
            S32 gx = (U32)ix % cols;
            const xVec3& v = row_verts[gx];
            F32 dx = v.x - Cx, dy = v.y - Cy, dz = v.z - Cz;
            F32 dist2 = dx * dx + dy * dy + dz * dz;
            if (dist2 >= r2) {
                continue;
            }

            F32 s = 1.0f - dist2 * ir2;
            F32 offset = s * mag;
            if (depress) {
                if (row_hmap[gx] > offset) {
                    row_hmap[gx] = offset;
                }
            } else {
                row_hmap[gx] += offset;
            }
        }
    }
}

void zForceFieldEffect::shade_sphere(xVec3* verts, xColor* colors, const xMat4x3&, const xFColor* shieldColor)
{
    const xMat4x3& cam_mat = *(xMat4x3*)RwFrameGetMatrix(RwCameraGetFrame(RwCameraGetCurrentCamera()));

    xVec3 cam_loc;
    xMat4x3ToLocal(&cam_loc, &ball_mat, &cam_mat.pos);
    F32 Cx = cam_loc.x, Cy = cam_loc.y, Cz = cam_loc.z;

    F32 iEmag = xinvsqrt(Cx * Cx + Cy * Cy + Cz * Cz);

    const F32* hmap = mesh.full_heightmap[mesh.active_heightmap];
    F32 halfHeight = 0.5f * midHeight;
    const xVec3* iv = mesh.verts;
    xVec3* ov = verts, *endov = ov + mesh.verts_size;
    xColor* color = colors;
    for (; ov != endov; iv++, ov++, color++) {
        S32 hmap_index = ov - verts;
        F32 height_offset = hmap[hmap_index];

        F32 Nx = iv->x, Nz = iv->z, Ny = iv->y;
        if (Ny > halfHeight)
            Ny -= halfHeight;
        else if (Ny < -halfHeight)
            Ny += halfHeight;
        else
            Ny = 0.0f;

        F32 height = 1.0f + height_offset;
        F32 Wx = height * Nx, Wy = height * Ny, Wz = height * Nz;
        ov->x = Wx;
        ov->y = iv->y * height;
        ov->z = Wz;

        F32 Ex = Cx - Wx, Ey = Cy - Wy, Ez = Cz - Wz;
        Ex *= iEmag; Ey *= iEmag; Ez *= iEmag;
        F32 EdotN = Ex * Nx + Ey * Ny + Ez * Nz;
        F32 s = height_offset * energy::height_glow + (1.0f - xabs(EdotN));
        s = CLAMP(s, 0.0f, 1.0f);

        F32 s2 = s * s, s3 = s2 * s, colorStr = 255.9f * (s3 * shieldColor->a);
        S32 red = (S32)(shieldColor->r * colorStr);
        S32 green = (S32)(shieldColor->g * colorStr);
        S32 blue = (S32)(shieldColor->b * colorStr);
        S32 glow = (S32)(255.9f * s2);
        *(U32*)color = glow + (blue << 8) + (green << 16) + (red << 24);
    }
}

void zForceFieldEffect::SceneSetup()
{
    RwTexture* texture = (RwTexture*)xSTFindAsset(xStrHash("fx_shield_arc"));

    xParticleBatchSystem batch_system;
    batch_system.context = NULL;
    batch_system.update = zNPCProjectileGrubArc::Update;
    batch_system.pool_type = PGT_POS_COLOR_SIZE_ROT_UV2;
    batch_system.rs.flags = 0;
    batch_system.rs.src_blend = rwBLENDONE;
    batch_system.rs.dst_blend = rwBLENDONE;
    batch_system.rs.texture = texture;
    batch_system.stride = sizeof(zNPCProjectileGrubArc::Particle);
    electricSystemID = xPARTICLEBATCHADDSYSTEM_NAMED(batch_system);

    zParticleCustomCreateSparkSystem(sparkSystemID, xStrHash("spark_single_blue"), "Shield Sparks");
    zParticleCustomCreateGlintSystem(glintSystemID, xStrHash("spark_single_blue_tail"), "Shield Sparks Glint");

    for (S32 i = 0; i < MAX_FORCE_FIELDS; i++) {
        FFEList[i].Setup();
    }
}

void zForceFieldEffect::EmitRandomRipple(F32 force)
{
    S32 heightmap_size = (mesh_rows - 1) * mesh_columns;
    U32 index = xrand_RandomChoice(heightmap_size);
    F32* hmap = mesh.heightmap[mesh.active_heightmap];
    hmap[index] += force;
}

void zForceFieldEffect::Setup()
{
    midHeight = 1.5f;
    sphereRows = 0;
    midRows = 0;

    Aold = 0.0f;
    Avel = 0.0f;
    create_sphere_mesh();
    load_energy_raster();

    ball_mat = g_I3;
    used = false;
    lastUsedTime = 0.0f;
}

zForceFieldEffect* zForceFieldEffect::GetForceField(F32 midHeight, F32 scale, const xVec3& offset, bool initalRipples)
{
    bool refreshNeeded = true;
    S32 freeIndex = -1;
    F32 oldestTime = 0.0f;
    for (S32 i = 0; i < MAX_FORCE_FIELDS; i++) {
        if (!FFEList[i].used) {
            if (freeIndex < 0 || oldestTime > FFEList[i].lastUsedTime) {
                oldestTime = FFEList[i].lastUsedTime;
                freeIndex = i;
            }
            if (midHeight == FFEList[i].midHeight) {
                freeIndex = i;
                refreshNeeded = false;
                break;
            }
        }
    }

    if (freeIndex < 0) {
        return NULL;
    }

    zForceFieldEffect& ffe = FFEList[freeIndex];
    ffe.used = true;
    ffe.overrideColor = false;
    ffe.distortShield = true;
    ffe.midHeight = midHeight;
    ffe.scale = scale;
    ffe.offset = offset;
    ffe.skipFrame = true;
    ffe.timeToNextRipple = 0.0f;
    ffe.baseShieldColor = color::default_color;
    ffe.shieldStrength = 1.0f;
    ffe.fadeTimer = fade_time;
    ffe.shieldDestroyed = false;
    ffe.electricModel = NULL;

    if (refreshNeeded) {
        ffe.unit_sphere_calc_vertices(ffe.mesh.verts, mesh_rows, mesh_columns);
        ffe.refresh_energy_uv();
        ffe.refresh_refract_color();
        ffe.refresh_cell_width_scale();
    }

    if (initalRipples) {
        ffe.EmitRandomRipple(initial_stablize_force);
        ffe.EmitRandomRipple(initial_stablize_force);
        ffe.EmitRandomRipple(initial_stablize_force);
        ffe.EmitRandomRipple(initial_stablize_force);
        ffe.EmitRandomRipple(initial_stablize_force);
    }

    return &FFEList[freeIndex];
}

void zForceFieldEffect::FreeForceField()
{
    used = false;
    lastUsedTime = iTimeGetGame();
}

void zForceFieldEffect::Move(const xMat4x3& mat)
{
    ball_mat = mat;
    xMat4x3ToWorld(&ball_mat.pos, &mat, &offset);
    xMat3x3MulScaleC(ball_mat, scale);
}

F32 zForceFieldEffect::GetShieldFadeOutTime()
{
    return fade_time;
}

void zForceFieldEffect::FadeOutShield()
{
    fadeTimer = -fade_time;
}

void zForceFieldEffect::updateColor(F32 dt)
{
    if (overrideColor) {
        currentColor = baseShieldColor;
    } else {
        if (shieldStrength <= color::transition_time) {
            baseShieldColor = color::mid_color;
        } else {
            F32 mult = 1.0f / (1.0f - color::transition_time);
            F32 colorStrength = mult * (shieldStrength - color::transition_time);
            baseShieldColor.r = colorStrength * (color::default_color.r - color::mid_color.r) + color::mid_color.r;
            baseShieldColor.g = colorStrength * (color::default_color.g - color::mid_color.g) + color::mid_color.g;
            baseShieldColor.b = colorStrength * (color::default_color.b - color::mid_color.b) + color::mid_color.b;
            baseShieldColor.a = colorStrength * (color::default_color.a - color::mid_color.a) + color::mid_color.a;
        }

        if (shieldStrength < color::strength_to_flicker)
            shieldColorCycle -= dt;
        else
            shieldColorCycle = color::transition_time;

        if (shieldColorCycle < 0.0f) {
            shieldColorCycle =
                shieldStrength * xrand_RandomFloatRange(color::min_flicker_time, color::max_flicker_time);
        }

        if (shieldColorCycle >= color::transition_time) {
            currentColor = baseShieldColor;
        } else {
            F32 colorStrength = shieldColorCycle / color::transition_time;
            currentColor.r = colorStrength * (baseShieldColor.r - color::weak_color.r) + color::weak_color.r;
            currentColor.g = colorStrength * (baseShieldColor.g - color::weak_color.g) + color::weak_color.g;
            currentColor.b = colorStrength * (baseShieldColor.b - color::weak_color.b) + color::weak_color.b;
            currentColor.a = colorStrength * (baseShieldColor.a - color::weak_color.a) + color::weak_color.a;
        }
    }

    if (fadeTimer > 0.0f) {
        fadeTimer -= dt;
        if (fadeTimer < 0.0f)
            fadeTimer = 0.0f;
        else
            currentColor.a *= 1.0f - fadeTimer / fade_time;
    }
    else if (fadeTimer < 0.0f) {
        fadeTimer += dt;
        if (fadeTimer > 0.0f)
            fadeTimer = 0.0f;
        else
            currentColor.a *= 1.0f + fadeTimer / fade_time;
    }
}

void zForceFieldEffect::Update(F32 dt)
{
    if (shieldStrength <= strength_to_ripple && shieldStrength > 0.0f) {
        timeToNextRipple -= dt * (strength_to_ripple / shieldStrength);
        if (timeToNextRipple <= 0.0f) {
            timeToNextRipple = ripple_time;
            EmitRandomRipple(ripple_force);
        }
    }

    EmitRandomRipple(0.05f);

    updateColor(dt);

    if (shieldDestroyed) {
        updateDestroyEffects(dt);
    }

    animate_heightmap(dt);

    energy_spin += energy::spin_speed * dt;
    energy_spin = xfmod(energy_spin, 1.0f);
}

void zForceFieldEffect::DestroyShield(F32 dt, xModelInstance* model)
{
    FadeOutShield();
    shieldDestroyed = true;
    electricModel = model;

    S32 num_particles = mesh.verts_size / spark::fraction;
    xVec3* locList = (xVec3*)xMEMPUSHTEMP(num_particles * sizeof(xVec3));
    xVec3* dirList = (xVec3*)xMEMPUSHTEMP(num_particles * sizeof(xVec3));
    F32* lenVelList = (F32*)xMEMPUSHTEMP(num_particles * sizeof(F32));

    xVec3* locPtr = locList;
    xVec3* dirPtr = dirList;
    F32* lenPtr = lenVelList;
    xVec3* vertPtr = mesh.verts;
    for (S32 particleCounter = num_particles; particleCounter > 0; particleCounter--) {
        xMat3x3RMulVec(dirPtr, &ball_mat, vertPtr);
        locPtr->Add(ball_mat.pos, *dirPtr);
        dirPtr->normalize();
        dirPtr->Scale(spark::velocity + spark::velocity_rand * xrand_GenRandFloat());
        *lenPtr = 1.0f;
        locPtr++, dirPtr++;
        lenPtr++; vertPtr += spark::fraction;
    }
    zParticleCustomEmitSpark(locList, dirList, num_particles, spark::lifetime, spark::life_rand, spark::size_min,
                             spark::size_rand, dt, spark::gravity, sparkSystemID);
    zParticleCustomEmitGlint(locList, dirList, lenVelList, num_particles, spark::lifetime, spark::life_rand,
                             spark::size_min, spark::size_rand, spark::glint_length_min, spark::glint_length_rand,
                             spark::glint_length_min, spark::glint_length_rand, dt, spark::gravity, glintSystemID);

    xMEMPOPTEMP(lenVelList);
    xMEMPOPTEMP(dirList);
    xMEMPOPTEMP(locList);
}

void zForceFieldEffect::updateDestroyEffects(F32 dt)
{
    if (electricModel)
        if (!xModelIsPreinstanced(electricModel))
            zNPCProjectileGrubArc::Emit(
                arcEmitRemaining, &sNPCProjectileGrubArcShieldBreakConfig, electricModel, NULL, dt, electricSystemID);
}

void zForceFieldEffect::RenderBack()
{
}

void zForceFieldEffect::RenderFront()
{
    if (skipFrame) {
        skipFrame = false;
        return;
    }

    static S32 rows = mesh_rows, cols = mesh_columns;
    S32 verts_size = mesh.verts_size, indices_size = mesh.strip_indices_size;
    U16* indices = mesh.strip_indices;
    xMat4x3 view_mat;

    xIMLockContext energy_lock;
    xIMLock(energy_lock, XIM_TRISTRIP, mesh.strip_indices_size);

    xVec3* verts = (xVec3*)xMEMPUSHTEMP(verts_size * sizeof(xVec3));
    xColor* colors = (xColor*)xMEMPUSHTEMP(verts_size * sizeof(xColor));
    shade_sphere(verts, colors, view_mat, &currentColor);
    copy_buffers(energy_lock, verts, colors);
    xMEMPOPTEMP(colors);
    xMEMPOPTEMP(verts);

    scroll_v(energy_lock.uv, mesh.energy_uv, indices_size, energy_spin);

    zRenderState(eRenderStateForceField);
    zRenderStateSetDirty(k_ZRENDERSTATE_SRCBLEND);
    zRenderStateSetDirty(k_ZRENDERSTATE_DESTBLEND);

    xRenderStateSetAlphaDiscard(0);
    RwRenderStateSet(rwRENDERSTATETEXTUREADDRESS, (void*)rwTEXTUREADDRESSWRAP);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, energy_raster);
    xRenderStateBlendAndZModesSet(rwBLENDONE, rwBLENDONE, FALSE, TRUE);
    xIMRender(energy_lock, &ball_mat, 0);
    RwRenderStateSet(rwRENDERSTATETEXTUREADDRESS, (void*)rwTEXTUREADDRESSCLAMP);
    xRenderStateResetAlphaDiscard();

    xIMUnlock(energy_lock);
}

S32 zForceFieldEffect::sortForceFields(const void* elem1, const void* elem2)
{
    const zForceFieldEffect* ffe1 = *(const zForceFieldEffect**)elem1;
    const zForceFieldEffect* ffe2 = *(const zForceFieldEffect**)elem2;

    if (!ffe1->used)
        return -1;
    if (!ffe2->used) {
        return 1;
    }
    // BUG: pos2 reads ffe1
    const xVec3& pos1 = ffe1->ball_mat.pos;
    const xVec3& pos2 = ffe1->ball_mat.pos;
    const xVec3& camPos = globals.cam->mat.pos;
    if (camPos.Distance2(pos1) < camPos.Distance2(pos2)) {
        return -1;
    }
    return 1;
}

void zForceFieldEffect::RenderAll()
{
    zForceFieldEffect* array[MAX_FORCE_FIELDS];
    for (S32 j = 0; j < MAX_FORCE_FIELDS; j++) {
        array[j] = &FFEList[j];
    }

    qsort(array, MAX_FORCE_FIELDS, sizeof(zForceFieldEffect*), sortForceFields);

    for (S32 i = 0; i < MAX_FORCE_FIELDS; i++) {
        if (array[i]->used) {
            array[i]->RenderBack();
            array[i]->RenderFront();
        }
    }
}

void zForceFieldEffect::ImpactSimple(const xVec3& loc, F32 force)
{
    xVec3 localLoc;
    xMat4x3ToLocal(&localLoc, &ball_mat, &loc);
    F32 dist2 = localLoc.length2();
    if (dist2 < EPSILON) {
        return;
    }

    nearest_point_on_shield(localLoc, localLoc);
    xVec2 center;
    nearest_surface_point(center, localLoc);
    impact_surface(center, localLoc, 0.4f, force, false);
}

void zForceFieldEffect::Impact(const xVec3& loc, F32 radius, F32 amount, bool depress)
{
    xVec3 localLoc;
    xMat4x3ToLocal(&localLoc, &ball_mat, &loc);
    F32 dist2 = localLoc.length2();
    if (dist2 < EPSILON) {
        return;
    }

    xVec2 center;
    nearest_surface_point(center, localLoc);
    impact_surface(center, localLoc, radius, amount, depress);
}
