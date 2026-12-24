/* AUTO-GENERATED from tools/raylib_api_6_2.json and tools/rlgl_api_6_2.json by tools/gen_raylib.py.
 * Compile-time C99/C11 ABI layout guard verifying all 35 Raylib 6.2 structs and
 * all 3 rlgl 6.0 structs against vendored raylib/{raylib,rlgl}.h (sizeof, alignof, offsetof).
 */

#include <stddef.h>
#include <stdint.h>
#include "raylib/raylib.h"
#include "raylib/rlgl.h"

#if defined(__STDC_VERSION__) && __STDC_VERSION__ >= 201112L
#define RL_STATIC_ASSERT(cond, tag, msg) _Static_assert((cond), msg)
#define RL_ALIGNOF(T) _Alignof(T)
#else
#define RL_STATIC_ASSERT(cond, tag, msg) typedef char rl_sa_##tag[(cond) ? 1 : -1]
#define RL_ALIGNOF(T) offsetof(struct { char _c; T _t; }, _t)
#endif

RL_STATIC_ASSERT(RAYLIB_VERSION_MAJOR == 6 && RAYLIB_VERSION_MINOR == 2, raylib_ver_6_2, "Expected vendored Raylib 6.2.x");
RL_STATIC_ASSERT(sizeof(void *) == 8, ptr_is_64bit, "Option 1 u64 raw pointer struct fields require a 64-bit target");
RL_STATIC_ASSERT(sizeof(bool) == 1, bool_is_1byte, "Expected 1-byte C _Bool");

/* Vector2: sizeof=8, alignof=4 */
RL_STATIC_ASSERT(sizeof(Vector2) == 8, sizeof_Vector2, "sizeof(Vector2) mismatch");
RL_STATIC_ASSERT(RL_ALIGNOF(Vector2) == 4, alignof_Vector2, "alignof(Vector2) mismatch");
RL_STATIC_ASSERT(offsetof(Vector2, x) == 0, offsetof_Vector2_x, "offsetof(Vector2, x) mismatch");
RL_STATIC_ASSERT(offsetof(Vector2, y) == 4, offsetof_Vector2_y, "offsetof(Vector2, y) mismatch");

/* Vector3: sizeof=12, alignof=4 */
RL_STATIC_ASSERT(sizeof(Vector3) == 12, sizeof_Vector3, "sizeof(Vector3) mismatch");
RL_STATIC_ASSERT(RL_ALIGNOF(Vector3) == 4, alignof_Vector3, "alignof(Vector3) mismatch");
RL_STATIC_ASSERT(offsetof(Vector3, x) == 0, offsetof_Vector3_x, "offsetof(Vector3, x) mismatch");
RL_STATIC_ASSERT(offsetof(Vector3, y) == 4, offsetof_Vector3_y, "offsetof(Vector3, y) mismatch");
RL_STATIC_ASSERT(offsetof(Vector3, z) == 8, offsetof_Vector3_z, "offsetof(Vector3, z) mismatch");

/* Vector4: sizeof=16, alignof=4 */
RL_STATIC_ASSERT(sizeof(Vector4) == 16, sizeof_Vector4, "sizeof(Vector4) mismatch");
RL_STATIC_ASSERT(RL_ALIGNOF(Vector4) == 4, alignof_Vector4, "alignof(Vector4) mismatch");
RL_STATIC_ASSERT(offsetof(Vector4, x) == 0, offsetof_Vector4_x, "offsetof(Vector4, x) mismatch");
RL_STATIC_ASSERT(offsetof(Vector4, y) == 4, offsetof_Vector4_y, "offsetof(Vector4, y) mismatch");
RL_STATIC_ASSERT(offsetof(Vector4, z) == 8, offsetof_Vector4_z, "offsetof(Vector4, z) mismatch");
RL_STATIC_ASSERT(offsetof(Vector4, w) == 12, offsetof_Vector4_w, "offsetof(Vector4, w) mismatch");

/* Matrix: sizeof=64, alignof=4 */
RL_STATIC_ASSERT(sizeof(Matrix) == 64, sizeof_Matrix, "sizeof(Matrix) mismatch");
RL_STATIC_ASSERT(RL_ALIGNOF(Matrix) == 4, alignof_Matrix, "alignof(Matrix) mismatch");
RL_STATIC_ASSERT(offsetof(Matrix, m0) == 0, offsetof_Matrix_m0, "offsetof(Matrix, m0) mismatch");
RL_STATIC_ASSERT(offsetof(Matrix, m4) == 4, offsetof_Matrix_m4, "offsetof(Matrix, m4) mismatch");
RL_STATIC_ASSERT(offsetof(Matrix, m8) == 8, offsetof_Matrix_m8, "offsetof(Matrix, m8) mismatch");
RL_STATIC_ASSERT(offsetof(Matrix, m12) == 12, offsetof_Matrix_m12, "offsetof(Matrix, m12) mismatch");
RL_STATIC_ASSERT(offsetof(Matrix, m1) == 16, offsetof_Matrix_m1, "offsetof(Matrix, m1) mismatch");
RL_STATIC_ASSERT(offsetof(Matrix, m5) == 20, offsetof_Matrix_m5, "offsetof(Matrix, m5) mismatch");
RL_STATIC_ASSERT(offsetof(Matrix, m9) == 24, offsetof_Matrix_m9, "offsetof(Matrix, m9) mismatch");
RL_STATIC_ASSERT(offsetof(Matrix, m13) == 28, offsetof_Matrix_m13, "offsetof(Matrix, m13) mismatch");
RL_STATIC_ASSERT(offsetof(Matrix, m2) == 32, offsetof_Matrix_m2, "offsetof(Matrix, m2) mismatch");
RL_STATIC_ASSERT(offsetof(Matrix, m6) == 36, offsetof_Matrix_m6, "offsetof(Matrix, m6) mismatch");
RL_STATIC_ASSERT(offsetof(Matrix, m10) == 40, offsetof_Matrix_m10, "offsetof(Matrix, m10) mismatch");
RL_STATIC_ASSERT(offsetof(Matrix, m14) == 44, offsetof_Matrix_m14, "offsetof(Matrix, m14) mismatch");
RL_STATIC_ASSERT(offsetof(Matrix, m3) == 48, offsetof_Matrix_m3, "offsetof(Matrix, m3) mismatch");
RL_STATIC_ASSERT(offsetof(Matrix, m7) == 52, offsetof_Matrix_m7, "offsetof(Matrix, m7) mismatch");
RL_STATIC_ASSERT(offsetof(Matrix, m11) == 56, offsetof_Matrix_m11, "offsetof(Matrix, m11) mismatch");
RL_STATIC_ASSERT(offsetof(Matrix, m15) == 60, offsetof_Matrix_m15, "offsetof(Matrix, m15) mismatch");

/* Color: sizeof=4, alignof=1 */
RL_STATIC_ASSERT(sizeof(Color) == 4, sizeof_Color, "sizeof(Color) mismatch");
RL_STATIC_ASSERT(RL_ALIGNOF(Color) == 1, alignof_Color, "alignof(Color) mismatch");
RL_STATIC_ASSERT(offsetof(Color, r) == 0, offsetof_Color_r, "offsetof(Color, r) mismatch");
RL_STATIC_ASSERT(offsetof(Color, g) == 1, offsetof_Color_g, "offsetof(Color, g) mismatch");
RL_STATIC_ASSERT(offsetof(Color, b) == 2, offsetof_Color_b, "offsetof(Color, b) mismatch");
RL_STATIC_ASSERT(offsetof(Color, a) == 3, offsetof_Color_a, "offsetof(Color, a) mismatch");

/* Rectangle: sizeof=16, alignof=4 */
RL_STATIC_ASSERT(sizeof(Rectangle) == 16, sizeof_Rectangle, "sizeof(Rectangle) mismatch");
RL_STATIC_ASSERT(RL_ALIGNOF(Rectangle) == 4, alignof_Rectangle, "alignof(Rectangle) mismatch");
RL_STATIC_ASSERT(offsetof(Rectangle, x) == 0, offsetof_Rectangle_x, "offsetof(Rectangle, x) mismatch");
RL_STATIC_ASSERT(offsetof(Rectangle, y) == 4, offsetof_Rectangle_y, "offsetof(Rectangle, y) mismatch");
RL_STATIC_ASSERT(offsetof(Rectangle, width) == 8, offsetof_Rectangle_width, "offsetof(Rectangle, width) mismatch");
RL_STATIC_ASSERT(offsetof(Rectangle, height) == 12, offsetof_Rectangle_height, "offsetof(Rectangle, height) mismatch");

/* Image: sizeof=24, alignof=8 */
RL_STATIC_ASSERT(sizeof(Image) == 24, sizeof_Image, "sizeof(Image) mismatch");
RL_STATIC_ASSERT(RL_ALIGNOF(Image) == 8, alignof_Image, "alignof(Image) mismatch");
RL_STATIC_ASSERT(offsetof(Image, data) == 0, offsetof_Image_data, "offsetof(Image, data) mismatch");
RL_STATIC_ASSERT(offsetof(Image, width) == 8, offsetof_Image_width, "offsetof(Image, width) mismatch");
RL_STATIC_ASSERT(offsetof(Image, height) == 12, offsetof_Image_height, "offsetof(Image, height) mismatch");
RL_STATIC_ASSERT(offsetof(Image, mipmaps) == 16, offsetof_Image_mipmaps, "offsetof(Image, mipmaps) mismatch");
RL_STATIC_ASSERT(offsetof(Image, format) == 20, offsetof_Image_format, "offsetof(Image, format) mismatch");

/* Texture: sizeof=20, alignof=4 */
RL_STATIC_ASSERT(sizeof(Texture) == 20, sizeof_Texture, "sizeof(Texture) mismatch");
RL_STATIC_ASSERT(RL_ALIGNOF(Texture) == 4, alignof_Texture, "alignof(Texture) mismatch");
RL_STATIC_ASSERT(offsetof(Texture, id) == 0, offsetof_Texture_id, "offsetof(Texture, id) mismatch");
RL_STATIC_ASSERT(offsetof(Texture, width) == 4, offsetof_Texture_width, "offsetof(Texture, width) mismatch");
RL_STATIC_ASSERT(offsetof(Texture, height) == 8, offsetof_Texture_height, "offsetof(Texture, height) mismatch");
RL_STATIC_ASSERT(offsetof(Texture, mipmaps) == 12, offsetof_Texture_mipmaps, "offsetof(Texture, mipmaps) mismatch");
RL_STATIC_ASSERT(offsetof(Texture, format) == 16, offsetof_Texture_format, "offsetof(Texture, format) mismatch");

/* RenderTexture: sizeof=44, alignof=4 */
RL_STATIC_ASSERT(sizeof(RenderTexture) == 44, sizeof_RenderTexture, "sizeof(RenderTexture) mismatch");
RL_STATIC_ASSERT(RL_ALIGNOF(RenderTexture) == 4, alignof_RenderTexture, "alignof(RenderTexture) mismatch");
RL_STATIC_ASSERT(offsetof(RenderTexture, id) == 0, offsetof_RenderTexture_id, "offsetof(RenderTexture, id) mismatch");
RL_STATIC_ASSERT(offsetof(RenderTexture, texture) == 4, offsetof_RenderTexture_texture, "offsetof(RenderTexture, texture) mismatch");
RL_STATIC_ASSERT(offsetof(RenderTexture, depth) == 24, offsetof_RenderTexture_depth, "offsetof(RenderTexture, depth) mismatch");

/* NPatchInfo: sizeof=36, alignof=4 */
RL_STATIC_ASSERT(sizeof(NPatchInfo) == 36, sizeof_NPatchInfo, "sizeof(NPatchInfo) mismatch");
RL_STATIC_ASSERT(RL_ALIGNOF(NPatchInfo) == 4, alignof_NPatchInfo, "alignof(NPatchInfo) mismatch");
RL_STATIC_ASSERT(offsetof(NPatchInfo, source) == 0, offsetof_NPatchInfo_source, "offsetof(NPatchInfo, source) mismatch");
RL_STATIC_ASSERT(offsetof(NPatchInfo, left) == 16, offsetof_NPatchInfo_left, "offsetof(NPatchInfo, left) mismatch");
RL_STATIC_ASSERT(offsetof(NPatchInfo, top) == 20, offsetof_NPatchInfo_top, "offsetof(NPatchInfo, top) mismatch");
RL_STATIC_ASSERT(offsetof(NPatchInfo, right) == 24, offsetof_NPatchInfo_right, "offsetof(NPatchInfo, right) mismatch");
RL_STATIC_ASSERT(offsetof(NPatchInfo, bottom) == 28, offsetof_NPatchInfo_bottom, "offsetof(NPatchInfo, bottom) mismatch");
RL_STATIC_ASSERT(offsetof(NPatchInfo, layout) == 32, offsetof_NPatchInfo_layout, "offsetof(NPatchInfo, layout) mismatch");

/* GlyphInfo: sizeof=40, alignof=8 */
RL_STATIC_ASSERT(sizeof(GlyphInfo) == 40, sizeof_GlyphInfo, "sizeof(GlyphInfo) mismatch");
RL_STATIC_ASSERT(RL_ALIGNOF(GlyphInfo) == 8, alignof_GlyphInfo, "alignof(GlyphInfo) mismatch");
RL_STATIC_ASSERT(offsetof(GlyphInfo, value) == 0, offsetof_GlyphInfo_value, "offsetof(GlyphInfo, value) mismatch");
RL_STATIC_ASSERT(offsetof(GlyphInfo, offsetX) == 4, offsetof_GlyphInfo_offsetX, "offsetof(GlyphInfo, offsetX) mismatch");
RL_STATIC_ASSERT(offsetof(GlyphInfo, offsetY) == 8, offsetof_GlyphInfo_offsetY, "offsetof(GlyphInfo, offsetY) mismatch");
RL_STATIC_ASSERT(offsetof(GlyphInfo, advanceX) == 12, offsetof_GlyphInfo_advanceX, "offsetof(GlyphInfo, advanceX) mismatch");
RL_STATIC_ASSERT(offsetof(GlyphInfo, image) == 16, offsetof_GlyphInfo_image, "offsetof(GlyphInfo, image) mismatch");

/* Font: sizeof=48, alignof=8 */
RL_STATIC_ASSERT(sizeof(Font) == 48, sizeof_Font, "sizeof(Font) mismatch");
RL_STATIC_ASSERT(RL_ALIGNOF(Font) == 8, alignof_Font, "alignof(Font) mismatch");
RL_STATIC_ASSERT(offsetof(Font, baseSize) == 0, offsetof_Font_baseSize, "offsetof(Font, baseSize) mismatch");
RL_STATIC_ASSERT(offsetof(Font, glyphCount) == 4, offsetof_Font_glyphCount, "offsetof(Font, glyphCount) mismatch");
RL_STATIC_ASSERT(offsetof(Font, glyphPadding) == 8, offsetof_Font_glyphPadding, "offsetof(Font, glyphPadding) mismatch");
RL_STATIC_ASSERT(offsetof(Font, texture) == 12, offsetof_Font_texture, "offsetof(Font, texture) mismatch");
RL_STATIC_ASSERT(offsetof(Font, recs) == 32, offsetof_Font_recs, "offsetof(Font, recs) mismatch");
RL_STATIC_ASSERT(offsetof(Font, glyphs) == 40, offsetof_Font_glyphs, "offsetof(Font, glyphs) mismatch");

/* Camera3D: sizeof=44, alignof=4 */
RL_STATIC_ASSERT(sizeof(Camera3D) == 44, sizeof_Camera3D, "sizeof(Camera3D) mismatch");
RL_STATIC_ASSERT(RL_ALIGNOF(Camera3D) == 4, alignof_Camera3D, "alignof(Camera3D) mismatch");
RL_STATIC_ASSERT(offsetof(Camera3D, position) == 0, offsetof_Camera3D_position, "offsetof(Camera3D, position) mismatch");
RL_STATIC_ASSERT(offsetof(Camera3D, target) == 12, offsetof_Camera3D_target, "offsetof(Camera3D, target) mismatch");
RL_STATIC_ASSERT(offsetof(Camera3D, up) == 24, offsetof_Camera3D_up, "offsetof(Camera3D, up) mismatch");
RL_STATIC_ASSERT(offsetof(Camera3D, fovy) == 36, offsetof_Camera3D_fovy, "offsetof(Camera3D, fovy) mismatch");
RL_STATIC_ASSERT(offsetof(Camera3D, projection) == 40, offsetof_Camera3D_projection, "offsetof(Camera3D, projection) mismatch");

/* Camera2D: sizeof=24, alignof=4 */
RL_STATIC_ASSERT(sizeof(Camera2D) == 24, sizeof_Camera2D, "sizeof(Camera2D) mismatch");
RL_STATIC_ASSERT(RL_ALIGNOF(Camera2D) == 4, alignof_Camera2D, "alignof(Camera2D) mismatch");
RL_STATIC_ASSERT(offsetof(Camera2D, offset) == 0, offsetof_Camera2D_offset, "offsetof(Camera2D, offset) mismatch");
RL_STATIC_ASSERT(offsetof(Camera2D, target) == 8, offsetof_Camera2D_target, "offsetof(Camera2D, target) mismatch");
RL_STATIC_ASSERT(offsetof(Camera2D, rotation) == 16, offsetof_Camera2D_rotation, "offsetof(Camera2D, rotation) mismatch");
RL_STATIC_ASSERT(offsetof(Camera2D, zoom) == 20, offsetof_Camera2D_zoom, "offsetof(Camera2D, zoom) mismatch");

/* Mesh: sizeof=120, alignof=8 */
RL_STATIC_ASSERT(sizeof(Mesh) == 120, sizeof_Mesh, "sizeof(Mesh) mismatch");
RL_STATIC_ASSERT(RL_ALIGNOF(Mesh) == 8, alignof_Mesh, "alignof(Mesh) mismatch");
RL_STATIC_ASSERT(offsetof(Mesh, vertexCount) == 0, offsetof_Mesh_vertexCount, "offsetof(Mesh, vertexCount) mismatch");
RL_STATIC_ASSERT(offsetof(Mesh, triangleCount) == 4, offsetof_Mesh_triangleCount, "offsetof(Mesh, triangleCount) mismatch");
RL_STATIC_ASSERT(offsetof(Mesh, vertices) == 8, offsetof_Mesh_vertices, "offsetof(Mesh, vertices) mismatch");
RL_STATIC_ASSERT(offsetof(Mesh, texcoords) == 16, offsetof_Mesh_texcoords, "offsetof(Mesh, texcoords) mismatch");
RL_STATIC_ASSERT(offsetof(Mesh, texcoords2) == 24, offsetof_Mesh_texcoords2, "offsetof(Mesh, texcoords2) mismatch");
RL_STATIC_ASSERT(offsetof(Mesh, normals) == 32, offsetof_Mesh_normals, "offsetof(Mesh, normals) mismatch");
RL_STATIC_ASSERT(offsetof(Mesh, tangents) == 40, offsetof_Mesh_tangents, "offsetof(Mesh, tangents) mismatch");
RL_STATIC_ASSERT(offsetof(Mesh, colors) == 48, offsetof_Mesh_colors, "offsetof(Mesh, colors) mismatch");
RL_STATIC_ASSERT(offsetof(Mesh, indices) == 56, offsetof_Mesh_indices, "offsetof(Mesh, indices) mismatch");
RL_STATIC_ASSERT(offsetof(Mesh, boneCount) == 64, offsetof_Mesh_boneCount, "offsetof(Mesh, boneCount) mismatch");
RL_STATIC_ASSERT(offsetof(Mesh, boneIndices) == 72, offsetof_Mesh_boneIndices, "offsetof(Mesh, boneIndices) mismatch");
RL_STATIC_ASSERT(offsetof(Mesh, boneWeights) == 80, offsetof_Mesh_boneWeights, "offsetof(Mesh, boneWeights) mismatch");
RL_STATIC_ASSERT(offsetof(Mesh, animVertices) == 88, offsetof_Mesh_animVertices, "offsetof(Mesh, animVertices) mismatch");
RL_STATIC_ASSERT(offsetof(Mesh, animNormals) == 96, offsetof_Mesh_animNormals, "offsetof(Mesh, animNormals) mismatch");
RL_STATIC_ASSERT(offsetof(Mesh, vaoId) == 104, offsetof_Mesh_vaoId, "offsetof(Mesh, vaoId) mismatch");
RL_STATIC_ASSERT(offsetof(Mesh, vboId) == 112, offsetof_Mesh_vboId, "offsetof(Mesh, vboId) mismatch");

/* Shader: sizeof=16, alignof=8 */
RL_STATIC_ASSERT(sizeof(Shader) == 16, sizeof_Shader, "sizeof(Shader) mismatch");
RL_STATIC_ASSERT(RL_ALIGNOF(Shader) == 8, alignof_Shader, "alignof(Shader) mismatch");
RL_STATIC_ASSERT(offsetof(Shader, id) == 0, offsetof_Shader_id, "offsetof(Shader, id) mismatch");
RL_STATIC_ASSERT(offsetof(Shader, locs) == 8, offsetof_Shader_locs, "offsetof(Shader, locs) mismatch");

/* MaterialMap: sizeof=28, alignof=4 */
RL_STATIC_ASSERT(sizeof(MaterialMap) == 28, sizeof_MaterialMap, "sizeof(MaterialMap) mismatch");
RL_STATIC_ASSERT(RL_ALIGNOF(MaterialMap) == 4, alignof_MaterialMap, "alignof(MaterialMap) mismatch");
RL_STATIC_ASSERT(offsetof(MaterialMap, texture) == 0, offsetof_MaterialMap_texture, "offsetof(MaterialMap, texture) mismatch");
RL_STATIC_ASSERT(offsetof(MaterialMap, color) == 20, offsetof_MaterialMap_color, "offsetof(MaterialMap, color) mismatch");
RL_STATIC_ASSERT(offsetof(MaterialMap, value) == 24, offsetof_MaterialMap_value, "offsetof(MaterialMap, value) mismatch");

/* Material: sizeof=40, alignof=8 */
RL_STATIC_ASSERT(sizeof(Material) == 40, sizeof_Material, "sizeof(Material) mismatch");
RL_STATIC_ASSERT(RL_ALIGNOF(Material) == 8, alignof_Material, "alignof(Material) mismatch");
RL_STATIC_ASSERT(offsetof(Material, shader) == 0, offsetof_Material_shader, "offsetof(Material, shader) mismatch");
RL_STATIC_ASSERT(offsetof(Material, maps) == 16, offsetof_Material_maps, "offsetof(Material, maps) mismatch");
RL_STATIC_ASSERT(offsetof(Material, params) == 24, offsetof_Material_params, "offsetof(Material, params) mismatch");

/* Transform: sizeof=40, alignof=4 */
RL_STATIC_ASSERT(sizeof(Transform) == 40, sizeof_Transform, "sizeof(Transform) mismatch");
RL_STATIC_ASSERT(RL_ALIGNOF(Transform) == 4, alignof_Transform, "alignof(Transform) mismatch");
RL_STATIC_ASSERT(offsetof(Transform, translation) == 0, offsetof_Transform_translation, "offsetof(Transform, translation) mismatch");
RL_STATIC_ASSERT(offsetof(Transform, rotation) == 12, offsetof_Transform_rotation, "offsetof(Transform, rotation) mismatch");
RL_STATIC_ASSERT(offsetof(Transform, scale) == 28, offsetof_Transform_scale, "offsetof(Transform, scale) mismatch");

/* BoneInfo: sizeof=36, alignof=4 */
RL_STATIC_ASSERT(sizeof(BoneInfo) == 36, sizeof_BoneInfo, "sizeof(BoneInfo) mismatch");
RL_STATIC_ASSERT(RL_ALIGNOF(BoneInfo) == 4, alignof_BoneInfo, "alignof(BoneInfo) mismatch");
RL_STATIC_ASSERT(offsetof(BoneInfo, name) == 0, offsetof_BoneInfo_name, "offsetof(BoneInfo, name) mismatch");
RL_STATIC_ASSERT(offsetof(BoneInfo, parent) == 32, offsetof_BoneInfo_parent, "offsetof(BoneInfo, parent) mismatch");

/* ModelSkeleton: sizeof=24, alignof=8 */
RL_STATIC_ASSERT(sizeof(ModelSkeleton) == 24, sizeof_ModelSkeleton, "sizeof(ModelSkeleton) mismatch");
RL_STATIC_ASSERT(RL_ALIGNOF(ModelSkeleton) == 8, alignof_ModelSkeleton, "alignof(ModelSkeleton) mismatch");
RL_STATIC_ASSERT(offsetof(ModelSkeleton, boneCount) == 0, offsetof_ModelSkeleton_boneCount, "offsetof(ModelSkeleton, boneCount) mismatch");
RL_STATIC_ASSERT(offsetof(ModelSkeleton, bones) == 8, offsetof_ModelSkeleton_bones, "offsetof(ModelSkeleton, bones) mismatch");
RL_STATIC_ASSERT(offsetof(ModelSkeleton, bindPose) == 16, offsetof_ModelSkeleton_bindPose, "offsetof(ModelSkeleton, bindPose) mismatch");

/* Model: sizeof=136, alignof=8 */
RL_STATIC_ASSERT(sizeof(Model) == 136, sizeof_Model, "sizeof(Model) mismatch");
RL_STATIC_ASSERT(RL_ALIGNOF(Model) == 8, alignof_Model, "alignof(Model) mismatch");
RL_STATIC_ASSERT(offsetof(Model, transform) == 0, offsetof_Model_transform, "offsetof(Model, transform) mismatch");
RL_STATIC_ASSERT(offsetof(Model, meshCount) == 64, offsetof_Model_meshCount, "offsetof(Model, meshCount) mismatch");
RL_STATIC_ASSERT(offsetof(Model, materialCount) == 68, offsetof_Model_materialCount, "offsetof(Model, materialCount) mismatch");
RL_STATIC_ASSERT(offsetof(Model, meshes) == 72, offsetof_Model_meshes, "offsetof(Model, meshes) mismatch");
RL_STATIC_ASSERT(offsetof(Model, materials) == 80, offsetof_Model_materials, "offsetof(Model, materials) mismatch");
RL_STATIC_ASSERT(offsetof(Model, meshMaterial) == 88, offsetof_Model_meshMaterial, "offsetof(Model, meshMaterial) mismatch");
RL_STATIC_ASSERT(offsetof(Model, skeleton) == 96, offsetof_Model_skeleton, "offsetof(Model, skeleton) mismatch");
RL_STATIC_ASSERT(offsetof(Model, currentPose) == 120, offsetof_Model_currentPose, "offsetof(Model, currentPose) mismatch");
RL_STATIC_ASSERT(offsetof(Model, boneMatrices) == 128, offsetof_Model_boneMatrices, "offsetof(Model, boneMatrices) mismatch");

/* ModelAnimation: sizeof=48, alignof=8 */
RL_STATIC_ASSERT(sizeof(ModelAnimation) == 48, sizeof_ModelAnimation, "sizeof(ModelAnimation) mismatch");
RL_STATIC_ASSERT(RL_ALIGNOF(ModelAnimation) == 8, alignof_ModelAnimation, "alignof(ModelAnimation) mismatch");
RL_STATIC_ASSERT(offsetof(ModelAnimation, name) == 0, offsetof_ModelAnimation_name, "offsetof(ModelAnimation, name) mismatch");
RL_STATIC_ASSERT(offsetof(ModelAnimation, boneCount) == 32, offsetof_ModelAnimation_boneCount, "offsetof(ModelAnimation, boneCount) mismatch");
RL_STATIC_ASSERT(offsetof(ModelAnimation, keyframeCount) == 36, offsetof_ModelAnimation_keyframeCount, "offsetof(ModelAnimation, keyframeCount) mismatch");
RL_STATIC_ASSERT(offsetof(ModelAnimation, keyframePoses) == 40, offsetof_ModelAnimation_keyframePoses, "offsetof(ModelAnimation, keyframePoses) mismatch");

/* Ray: sizeof=24, alignof=4 */
RL_STATIC_ASSERT(sizeof(Ray) == 24, sizeof_Ray, "sizeof(Ray) mismatch");
RL_STATIC_ASSERT(RL_ALIGNOF(Ray) == 4, alignof_Ray, "alignof(Ray) mismatch");
RL_STATIC_ASSERT(offsetof(Ray, position) == 0, offsetof_Ray_position, "offsetof(Ray, position) mismatch");
RL_STATIC_ASSERT(offsetof(Ray, direction) == 12, offsetof_Ray_direction, "offsetof(Ray, direction) mismatch");

/* RayCollision: sizeof=32, alignof=4 */
RL_STATIC_ASSERT(sizeof(RayCollision) == 32, sizeof_RayCollision, "sizeof(RayCollision) mismatch");
RL_STATIC_ASSERT(RL_ALIGNOF(RayCollision) == 4, alignof_RayCollision, "alignof(RayCollision) mismatch");
RL_STATIC_ASSERT(offsetof(RayCollision, hit) == 0, offsetof_RayCollision_hit, "offsetof(RayCollision, hit) mismatch");
RL_STATIC_ASSERT(offsetof(RayCollision, distance) == 4, offsetof_RayCollision_distance, "offsetof(RayCollision, distance) mismatch");
RL_STATIC_ASSERT(offsetof(RayCollision, point) == 8, offsetof_RayCollision_point, "offsetof(RayCollision, point) mismatch");
RL_STATIC_ASSERT(offsetof(RayCollision, normal) == 20, offsetof_RayCollision_normal, "offsetof(RayCollision, normal) mismatch");

/* BoundingBox: sizeof=24, alignof=4 */
RL_STATIC_ASSERT(sizeof(BoundingBox) == 24, sizeof_BoundingBox, "sizeof(BoundingBox) mismatch");
RL_STATIC_ASSERT(RL_ALIGNOF(BoundingBox) == 4, alignof_BoundingBox, "alignof(BoundingBox) mismatch");
RL_STATIC_ASSERT(offsetof(BoundingBox, min) == 0, offsetof_BoundingBox_min, "offsetof(BoundingBox, min) mismatch");
RL_STATIC_ASSERT(offsetof(BoundingBox, max) == 12, offsetof_BoundingBox_max, "offsetof(BoundingBox, max) mismatch");

/* Wave: sizeof=24, alignof=8 */
RL_STATIC_ASSERT(sizeof(Wave) == 24, sizeof_Wave, "sizeof(Wave) mismatch");
RL_STATIC_ASSERT(RL_ALIGNOF(Wave) == 8, alignof_Wave, "alignof(Wave) mismatch");
RL_STATIC_ASSERT(offsetof(Wave, frameCount) == 0, offsetof_Wave_frameCount, "offsetof(Wave, frameCount) mismatch");
RL_STATIC_ASSERT(offsetof(Wave, sampleRate) == 4, offsetof_Wave_sampleRate, "offsetof(Wave, sampleRate) mismatch");
RL_STATIC_ASSERT(offsetof(Wave, sampleSize) == 8, offsetof_Wave_sampleSize, "offsetof(Wave, sampleSize) mismatch");
RL_STATIC_ASSERT(offsetof(Wave, channels) == 12, offsetof_Wave_channels, "offsetof(Wave, channels) mismatch");
RL_STATIC_ASSERT(offsetof(Wave, data) == 16, offsetof_Wave_data, "offsetof(Wave, data) mismatch");

/* AudioStream: sizeof=32, alignof=8 */
RL_STATIC_ASSERT(sizeof(AudioStream) == 32, sizeof_AudioStream, "sizeof(AudioStream) mismatch");
RL_STATIC_ASSERT(RL_ALIGNOF(AudioStream) == 8, alignof_AudioStream, "alignof(AudioStream) mismatch");
RL_STATIC_ASSERT(offsetof(AudioStream, buffer) == 0, offsetof_AudioStream_buffer, "offsetof(AudioStream, buffer) mismatch");
RL_STATIC_ASSERT(offsetof(AudioStream, processor) == 8, offsetof_AudioStream_processor, "offsetof(AudioStream, processor) mismatch");
RL_STATIC_ASSERT(offsetof(AudioStream, sampleRate) == 16, offsetof_AudioStream_sampleRate, "offsetof(AudioStream, sampleRate) mismatch");
RL_STATIC_ASSERT(offsetof(AudioStream, sampleSize) == 20, offsetof_AudioStream_sampleSize, "offsetof(AudioStream, sampleSize) mismatch");
RL_STATIC_ASSERT(offsetof(AudioStream, channels) == 24, offsetof_AudioStream_channels, "offsetof(AudioStream, channels) mismatch");

/* Sound: sizeof=40, alignof=8 */
RL_STATIC_ASSERT(sizeof(Sound) == 40, sizeof_Sound, "sizeof(Sound) mismatch");
RL_STATIC_ASSERT(RL_ALIGNOF(Sound) == 8, alignof_Sound, "alignof(Sound) mismatch");
RL_STATIC_ASSERT(offsetof(Sound, stream) == 0, offsetof_Sound_stream, "offsetof(Sound, stream) mismatch");
RL_STATIC_ASSERT(offsetof(Sound, frameCount) == 32, offsetof_Sound_frameCount, "offsetof(Sound, frameCount) mismatch");

/* Music: sizeof=56, alignof=8 */
RL_STATIC_ASSERT(sizeof(Music) == 56, sizeof_Music, "sizeof(Music) mismatch");
RL_STATIC_ASSERT(RL_ALIGNOF(Music) == 8, alignof_Music, "alignof(Music) mismatch");
RL_STATIC_ASSERT(offsetof(Music, stream) == 0, offsetof_Music_stream, "offsetof(Music, stream) mismatch");
RL_STATIC_ASSERT(offsetof(Music, frameCount) == 32, offsetof_Music_frameCount, "offsetof(Music, frameCount) mismatch");
RL_STATIC_ASSERT(offsetof(Music, looping) == 36, offsetof_Music_looping, "offsetof(Music, looping) mismatch");
RL_STATIC_ASSERT(offsetof(Music, ctxType) == 40, offsetof_Music_ctxType, "offsetof(Music, ctxType) mismatch");
RL_STATIC_ASSERT(offsetof(Music, ctxData) == 48, offsetof_Music_ctxData, "offsetof(Music, ctxData) mismatch");

/* VrDeviceInfo: sizeof=60, alignof=4 */
RL_STATIC_ASSERT(sizeof(VrDeviceInfo) == 60, sizeof_VrDeviceInfo, "sizeof(VrDeviceInfo) mismatch");
RL_STATIC_ASSERT(RL_ALIGNOF(VrDeviceInfo) == 4, alignof_VrDeviceInfo, "alignof(VrDeviceInfo) mismatch");
RL_STATIC_ASSERT(offsetof(VrDeviceInfo, hResolution) == 0, offsetof_VrDeviceInfo_hResolution, "offsetof(VrDeviceInfo, hResolution) mismatch");
RL_STATIC_ASSERT(offsetof(VrDeviceInfo, vResolution) == 4, offsetof_VrDeviceInfo_vResolution, "offsetof(VrDeviceInfo, vResolution) mismatch");
RL_STATIC_ASSERT(offsetof(VrDeviceInfo, hScreenSize) == 8, offsetof_VrDeviceInfo_hScreenSize, "offsetof(VrDeviceInfo, hScreenSize) mismatch");
RL_STATIC_ASSERT(offsetof(VrDeviceInfo, vScreenSize) == 12, offsetof_VrDeviceInfo_vScreenSize, "offsetof(VrDeviceInfo, vScreenSize) mismatch");
RL_STATIC_ASSERT(offsetof(VrDeviceInfo, eyeToScreenDistance) == 16, offsetof_VrDeviceInfo_eyeToScreenDistance, "offsetof(VrDeviceInfo, eyeToScreenDistance) mismatch");
RL_STATIC_ASSERT(offsetof(VrDeviceInfo, lensSeparationDistance) == 20, offsetof_VrDeviceInfo_lensSeparationDistance, "offsetof(VrDeviceInfo, lensSeparationDistance) mismatch");
RL_STATIC_ASSERT(offsetof(VrDeviceInfo, interpupillaryDistance) == 24, offsetof_VrDeviceInfo_interpupillaryDistance, "offsetof(VrDeviceInfo, interpupillaryDistance) mismatch");
RL_STATIC_ASSERT(offsetof(VrDeviceInfo, lensDistortionValues) == 28, offsetof_VrDeviceInfo_lensDistortionValues, "offsetof(VrDeviceInfo, lensDistortionValues) mismatch");
RL_STATIC_ASSERT(offsetof(VrDeviceInfo, chromaAbCorrection) == 44, offsetof_VrDeviceInfo_chromaAbCorrection, "offsetof(VrDeviceInfo, chromaAbCorrection) mismatch");

/* VrStereoConfig: sizeof=304, alignof=4 */
RL_STATIC_ASSERT(sizeof(VrStereoConfig) == 304, sizeof_VrStereoConfig, "sizeof(VrStereoConfig) mismatch");
RL_STATIC_ASSERT(RL_ALIGNOF(VrStereoConfig) == 4, alignof_VrStereoConfig, "alignof(VrStereoConfig) mismatch");
RL_STATIC_ASSERT(offsetof(VrStereoConfig, projection) == 0, offsetof_VrStereoConfig_projection, "offsetof(VrStereoConfig, projection) mismatch");
RL_STATIC_ASSERT(offsetof(VrStereoConfig, viewOffset) == 128, offsetof_VrStereoConfig_viewOffset, "offsetof(VrStereoConfig, viewOffset) mismatch");
RL_STATIC_ASSERT(offsetof(VrStereoConfig, leftLensCenter) == 256, offsetof_VrStereoConfig_leftLensCenter, "offsetof(VrStereoConfig, leftLensCenter) mismatch");
RL_STATIC_ASSERT(offsetof(VrStereoConfig, rightLensCenter) == 264, offsetof_VrStereoConfig_rightLensCenter, "offsetof(VrStereoConfig, rightLensCenter) mismatch");
RL_STATIC_ASSERT(offsetof(VrStereoConfig, leftScreenCenter) == 272, offsetof_VrStereoConfig_leftScreenCenter, "offsetof(VrStereoConfig, leftScreenCenter) mismatch");
RL_STATIC_ASSERT(offsetof(VrStereoConfig, rightScreenCenter) == 280, offsetof_VrStereoConfig_rightScreenCenter, "offsetof(VrStereoConfig, rightScreenCenter) mismatch");
RL_STATIC_ASSERT(offsetof(VrStereoConfig, scale) == 288, offsetof_VrStereoConfig_scale, "offsetof(VrStereoConfig, scale) mismatch");
RL_STATIC_ASSERT(offsetof(VrStereoConfig, scaleIn) == 296, offsetof_VrStereoConfig_scaleIn, "offsetof(VrStereoConfig, scaleIn) mismatch");

/* FilePathList: sizeof=16, alignof=8 */
RL_STATIC_ASSERT(sizeof(FilePathList) == 16, sizeof_FilePathList, "sizeof(FilePathList) mismatch");
RL_STATIC_ASSERT(RL_ALIGNOF(FilePathList) == 8, alignof_FilePathList, "alignof(FilePathList) mismatch");
RL_STATIC_ASSERT(offsetof(FilePathList, count) == 0, offsetof_FilePathList_count, "offsetof(FilePathList, count) mismatch");
RL_STATIC_ASSERT(offsetof(FilePathList, paths) == 8, offsetof_FilePathList_paths, "offsetof(FilePathList, paths) mismatch");

/* AutomationEvent: sizeof=24, alignof=4 */
RL_STATIC_ASSERT(sizeof(AutomationEvent) == 24, sizeof_AutomationEvent, "sizeof(AutomationEvent) mismatch");
RL_STATIC_ASSERT(RL_ALIGNOF(AutomationEvent) == 4, alignof_AutomationEvent, "alignof(AutomationEvent) mismatch");
RL_STATIC_ASSERT(offsetof(AutomationEvent, frame) == 0, offsetof_AutomationEvent_frame, "offsetof(AutomationEvent, frame) mismatch");
RL_STATIC_ASSERT(offsetof(AutomationEvent, type) == 4, offsetof_AutomationEvent_type, "offsetof(AutomationEvent, type) mismatch");
RL_STATIC_ASSERT(offsetof(AutomationEvent, params) == 8, offsetof_AutomationEvent_params, "offsetof(AutomationEvent, params) mismatch");

/* AutomationEventList: sizeof=16, alignof=8 */
RL_STATIC_ASSERT(sizeof(AutomationEventList) == 16, sizeof_AutomationEventList, "sizeof(AutomationEventList) mismatch");
RL_STATIC_ASSERT(RL_ALIGNOF(AutomationEventList) == 8, alignof_AutomationEventList, "alignof(AutomationEventList) mismatch");
RL_STATIC_ASSERT(offsetof(AutomationEventList, capacity) == 0, offsetof_AutomationEventList_capacity, "offsetof(AutomationEventList, capacity) mismatch");
RL_STATIC_ASSERT(offsetof(AutomationEventList, count) == 4, offsetof_AutomationEventList_count, "offsetof(AutomationEventList, count) mismatch");
RL_STATIC_ASSERT(offsetof(AutomationEventList, events) == 8, offsetof_AutomationEventList_events, "offsetof(AutomationEventList, events) mismatch");

/* rlgl 6.0 structs (desktop GRAPHICS_API_OPENGL_33 profile) */
/* rlVertexBuffer: sizeof=72, alignof=8 */
RL_STATIC_ASSERT(sizeof(rlVertexBuffer) == 72, sizeof_rlVertexBuffer, "sizeof(rlVertexBuffer) mismatch");
RL_STATIC_ASSERT(RL_ALIGNOF(rlVertexBuffer) == 8, alignof_rlVertexBuffer, "alignof(rlVertexBuffer) mismatch");
RL_STATIC_ASSERT(offsetof(rlVertexBuffer, elementCount) == 0, offsetof_rlVertexBuffer_elementCount, "offsetof(rlVertexBuffer, elementCount) mismatch");
RL_STATIC_ASSERT(offsetof(rlVertexBuffer, vertices) == 8, offsetof_rlVertexBuffer_vertices, "offsetof(rlVertexBuffer, vertices) mismatch");
RL_STATIC_ASSERT(offsetof(rlVertexBuffer, texcoords) == 16, offsetof_rlVertexBuffer_texcoords, "offsetof(rlVertexBuffer, texcoords) mismatch");
RL_STATIC_ASSERT(offsetof(rlVertexBuffer, normals) == 24, offsetof_rlVertexBuffer_normals, "offsetof(rlVertexBuffer, normals) mismatch");
RL_STATIC_ASSERT(offsetof(rlVertexBuffer, colors) == 32, offsetof_rlVertexBuffer_colors, "offsetof(rlVertexBuffer, colors) mismatch");
RL_STATIC_ASSERT(offsetof(rlVertexBuffer, indices) == 40, offsetof_rlVertexBuffer_indices, "offsetof(rlVertexBuffer, indices) mismatch");
RL_STATIC_ASSERT(offsetof(rlVertexBuffer, vaoId) == 48, offsetof_rlVertexBuffer_vaoId, "offsetof(rlVertexBuffer, vaoId) mismatch");
RL_STATIC_ASSERT(offsetof(rlVertexBuffer, vboId) == 52, offsetof_rlVertexBuffer_vboId, "offsetof(rlVertexBuffer, vboId) mismatch");

/* rlDrawCall: sizeof=16, alignof=4 */
RL_STATIC_ASSERT(sizeof(rlDrawCall) == 16, sizeof_rlDrawCall, "sizeof(rlDrawCall) mismatch");
RL_STATIC_ASSERT(RL_ALIGNOF(rlDrawCall) == 4, alignof_rlDrawCall, "alignof(rlDrawCall) mismatch");
RL_STATIC_ASSERT(offsetof(rlDrawCall, mode) == 0, offsetof_rlDrawCall_mode, "offsetof(rlDrawCall, mode) mismatch");
RL_STATIC_ASSERT(offsetof(rlDrawCall, vertexCount) == 4, offsetof_rlDrawCall_vertexCount, "offsetof(rlDrawCall, vertexCount) mismatch");
RL_STATIC_ASSERT(offsetof(rlDrawCall, vertexAlignment) == 8, offsetof_rlDrawCall_vertexAlignment, "offsetof(rlDrawCall, vertexAlignment) mismatch");
RL_STATIC_ASSERT(offsetof(rlDrawCall, textureId) == 12, offsetof_rlDrawCall_textureId, "offsetof(rlDrawCall, textureId) mismatch");

/* rlRenderBatch: sizeof=32, alignof=8 */
RL_STATIC_ASSERT(sizeof(rlRenderBatch) == 32, sizeof_rlRenderBatch, "sizeof(rlRenderBatch) mismatch");
RL_STATIC_ASSERT(RL_ALIGNOF(rlRenderBatch) == 8, alignof_rlRenderBatch, "alignof(rlRenderBatch) mismatch");
RL_STATIC_ASSERT(offsetof(rlRenderBatch, bufferCount) == 0, offsetof_rlRenderBatch_bufferCount, "offsetof(rlRenderBatch, bufferCount) mismatch");
RL_STATIC_ASSERT(offsetof(rlRenderBatch, currentBuffer) == 4, offsetof_rlRenderBatch_currentBuffer, "offsetof(rlRenderBatch, currentBuffer) mismatch");
RL_STATIC_ASSERT(offsetof(rlRenderBatch, vertexBuffer) == 8, offsetof_rlRenderBatch_vertexBuffer, "offsetof(rlRenderBatch, vertexBuffer) mismatch");
RL_STATIC_ASSERT(offsetof(rlRenderBatch, draws) == 16, offsetof_rlRenderBatch_draws, "offsetof(rlRenderBatch, draws) mismatch");
RL_STATIC_ASSERT(offsetof(rlRenderBatch, drawCounter) == 24, offsetof_rlRenderBatch_drawCounter, "offsetof(rlRenderBatch, drawCounter) mismatch");
RL_STATIC_ASSERT(offsetof(rlRenderBatch, currentDepth) == 28, offsetof_rlRenderBatch_currentDepth, "offsetof(rlRenderBatch, currentDepth) mismatch");

int rl_blood_abi_check_ok(void) { return 1; }

static int g_rl_blood_test_log_hits = 0;
void rl_blood_test_reset_log_hits(void) { g_rl_blood_test_log_hits = 0; }
void rl_blood_test_inc_log_hits(void) { g_rl_blood_test_log_hits += 1; }
int rl_blood_test_get_log_hits(void) { return g_rl_blood_test_log_hits; }
