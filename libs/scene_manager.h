#ifndef SCENE_MANAGER_H
#define SCENE_MANAGER_H

#include <vector>
#include <algorithm>

#include "view_system.h"
#include "quadtree.h"


const uint DEFAULT_QTREE_CAPACITY = 100;
const uint DEFAULT_QTREE_UPDATE_FREQUENCY = 20;
const uint DEFAULT_EYE_DIST_UPDATE_FREQUENCY = 20;


struct SceneObject {
	SceneObject();
	~SceneObject();


	bool _visible;
	AABB_2D * _aabb_scene;
	bool _moved; // inutilisé pour l'instant ; indique si l'objet a bougé, pourrait permettre d'éviter certains test si en + caméra ne bouge pas
	number _eye_dist;
};


struct SceneManager {
	SceneManager();
	SceneManager(ViewSystem * view_system, AABB_2D * aabb, uint qtree_capacity = DEFAULT_QTREE_CAPACITY, uint qtree_update_frequency = DEFAULT_QTREE_UPDATE_FREQUENCY, uint eye_dist_update_frequency = DEFAULT_EYE_DIST_UPDATE_FREQUENCY, number eye_dist_max = -1.0);
	~SceneManager();
	void add_object(SceneObject * obj);
	void remove_object(SceneObject * obj);
	void anim();


	ViewSystem * _view_system;
	QuadTree<SceneObject *> * _qtree;
	std::vector<SceneObject *> _objects;
	uint _anim_count;
	uint _qtree_update_frequency;
	uint _eye_dist_update_frequency;
	number _eye_dist_max;
	qtree_intersection_function_type _visibility_test;
};

#endif
