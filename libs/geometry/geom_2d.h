#ifndef GEOM_2D_H
#define GEOM_2D_H

#include <string>
#include <vector>
#include <utility>
#include <tuple>
#include <algorithm>

#define GLM_FORCE_RADIANS
#include <glm/glm.hpp>

#include "utility/typedefs.h"
#include "utility/utile.h"
#include "geometry/bbox_2d.h"
#include "geometry/polygon_2d.h"


// 1.0 / 3.0
const number THIRD = 1.0 / 3.0;
// utilisé pour comparaison number à 0.0
const number EPSILON = 1e-6;


// fonctions basiques ; static augmente considérablement la vitesse d'exécution

static inline pt_2d rot(const pt_2d & v, number alpha) {
	return pt_2d(v.x * cos(alpha) - v.y * sin(alpha), v.x * sin(alpha) + v.y * cos(alpha));
}
static inline number norm(const pt_2d & v) {
	return sqrt(v.x * v.x + v.y * v.y);
}
static inline number norm2(const pt_2d & v) {
	return v.x * v.x + v.y * v.y;
}
static inline number dist(const pt_2d & p1, const pt_2d & p2) {
	return sqrt((p1.x - p2.x) * (p1.x - p2.x) + (p1.y - p2.y) * (p1.y - p2.y));
}
static inline number dist2(const pt_2d & p1, const pt_2d & p2) {
	return (p1.x - p2.x) * (p1.x - p2.x) + (p1.y - p2.y) * (p1.y - p2.y);
}
static inline pt_2d normalized(const pt_2d & v) {
	return v / sqrt(v.x * v.x + v.y * v.y);
}
static inline number scal(const pt_2d & u, const pt_2d & v) {
	return u.x * v.x + u.y * v.y;
}
static inline number determinant(const pt_2d & u, const pt_2d & v) {
	return u.x * v.y - u.y * v.x;
}
static inline pt_2d proj(const pt_2d & v2proj, const pt_2d & v_proj_on) {
	pt_2d v_unit = normalized(v_proj_on);
	number s = scal(v2proj, v_unit);
	return s * v_unit;
}
static inline number angle(const pt_2d & u, const pt_2d & v) {
	return atan2(determinant(u, v), scal(u, v));
}
// renvoie la norme de la composante z du prod vectoriel
static inline number cross2d(const pt_2d & v1, const pt_2d & v2) {
	return v1.x * v2.y - v1.y * v2.x;
}
// est-ce que situé en pt_ref, regardant vers dir_ref, pt_test est à gauche
static inline bool is_left(const pt_2d & pt_ref, const pt_2d & dir_ref, const pt_2d & pt_test) {
	return cross2d(pt_2d(pt_test - pt_ref), dir_ref) <= 0.0;
}
static inline bool is_ccw(const pt_2d & pt1, const pt_2d & pt2, const pt_2d & pt3) {
	return (pt2.x - pt1.x) * (pt3.y - pt1.y) - (pt3.x - pt1.x) * (pt2.y - pt1.y) > 0.0;
}

bool is_ccw(const std::vector<pt_2d> & pts);

// à supprimer ?
void rotation_float2mat(float rot, mat_2d & mat);

// tests AABB
bool point_in_aabb2d(const pt_2d & pt, const AABB_2D * aabb);
bool aabb2d_intersects_aabb2d(const AABB_2D * aabb_1, const AABB_2D * aabb_2);
bool aabb2d_contains_aabb2d(const AABB_2D * big_aabb, const AABB_2D * small_aabb);
bool ray_intersects_aabb2d(const pt_2d & ray_origin, const pt_2d & ray_dir, const AABB_2D * aabb, pt_2d & contact_pt, pt_2d & contact_normal, number & t_hit_near);

// tests BBOX
bool bbox2d_intersects_bbox2d(const BBox_2D * bbox1, const BBox_2D * bbox2, pt_2d * axis, number * overlap, uint * idx_pt, bool * is_pt_in_poly1);
bool bbox2d_intersects_bbox2d(const BBox_2D * bbox1, const BBox_2D * bbox2);
bool pt_in_bbox2d(const pt_2d & pt, const BBox_2D * bbox);
std::pair<BBOX_SIDE, BBOX_CORNER> bbox2d_side_corner(const BBox_2D * bbox, const pt_2d & pt);

// tests segments / droites
bool segment_intersects_segment(const pt_2d & pt1_begin, const pt_2d & pt1_end, const pt_2d & pt2_begin, const pt_2d & pt2_end, pt_2d * result, bool exclude_seg1_extremities=false, bool exclude_seg2_extremities=false);
bool ray_intersects_segment(const pt_2d & origin, const pt_2d & direction, const pt_2d & pt_begin, const pt_2d & pt_end, pt_2d * result);
bool ray_intersects_ray(const pt_2d & origin1, const pt_2d & direction1, const pt_2d & origin2, const pt_2d & direction2, pt_2d * result);
bool distance_segment_pt(const pt_2d & seg1, const pt_2d & seg2, const pt_2d & pt, number * dist, pt_2d * proj);

// tests Polygon
bool is_pt_inside_poly(const pt_2d & pt, const Polygon2D * poly);
bool is_poly_inside_poly(const Polygon2D * small_poly, const Polygon2D * big_poly);
bool poly_intersects_poly(const Polygon2D * poly1, const Polygon2D * poly2, pt_2d * axis, number * overlap, uint * idx_pt, bool * is_pt_in_poly1);
bool segment_intersects_poly(const pt_2d & pt_begin, const pt_2d & pt_end, const Polygon2D * poly, pt_2d * result);
bool segment_intersects_poly_multi(const pt_2d & pt_begin, const pt_2d & pt_end, const Polygon2D * poly, std::vector<pt_2d> * result);
number distance_poly_pt(const Polygon2D * poly, const pt_2d & pt, pt_2d * proj);
number distance_poly_segment(const Polygon2D * poly, const pt_2d & seg1, const pt_2d & seg2, pt_2d * proj);

// tests cercle
std::pair<pt_2d, number> circumcircle(const pt_2d & circle_pt1, const pt_2d & circle_pt2, const pt_2d & circle_pt3);
bool point_in_circumcircle(const pt_2d & circle_pt1, const pt_2d & circle_pt2, const pt_2d & circle_pt3, const pt_2d & pt);
bool point_in_circle(const pt_2d & center, number radius, const pt_2d & pt);
void get_circle_center(const pt_2d & circle_pt1, const pt_2d & circle_pt2, const pt_2d & circle_pt3, pt_2d & center, number * radius);
bool is_quad_convex(const pt_2d * pts);

// enveloppe convexe
void convex_hull_2d(std::vector<pt_2d> & pts);

std::vector<pt_2d> circle_vertices(const pt_2d & center, number radius, uint n_pts);


#endif
