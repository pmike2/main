#include "scene_manager.h"


// ------------------------------------------------------------------
SceneObject::SceneObject() : _aabb(NULL), _visible(true), _moved(false), _eye_dist(0.0) {

}


/*SceneObject::SceneObject(AABB_2D * aabb) : _aabb(aabb), _visible(false), _moved(false), _eye_dist(0.0) {

}*/


SceneObject::~SceneObject() {
	
}


// ------------------------------------------------------------------
SceneManager::SceneManager() {

}


SceneManager::SceneManager(ViewSystem * view_system, AABB_2D * aabb, uint qtree_capacity, uint qtree_update_frequency, uint eye_dist_update_frequency, number eye_dist_max) :
	_view_system(view_system), _anim_count(0), _qtree_update_frequency(qtree_update_frequency), _eye_dist_update_frequency(eye_dist_update_frequency), _eye_dist_max(eye_dist_max)
{
	_qtree = new QuadTree<SceneObject *>(qtree_capacity, aabb);
	_visibility_test = [this](AABB_2D * aabb) { return _view_system->intersects_aabb_2d(aabb); };
}


SceneManager::~SceneManager() {
	delete _qtree;
	_objects.clear();
}


void SceneManager::add_object(SceneObject * obj) {
	_objects.push_back(obj);
	_qtree->insert(obj, obj->_aabb);
	pt_2d c = obj->_aabb->center();
	obj->_eye_dist = (c.x - _view_system->_eye.x) * (c.x - _view_system->_eye.x) + (c.y - _view_system->_eye.y) * (c.y - _view_system->_eye.y);
}


void SceneManager::remove_object(SceneObject * obj) {
	std::vector<SceneObject *>::iterator position = std::find(_objects.begin(), _objects.end(), obj);
	if (position != _objects.end()) {
		_objects.erase(position);
	}
	_qtree->remove(obj);
}


void SceneManager::anim() {
	bool verbose = false;

	_anim_count++;
	if (_anim_count > 1e8) {
		_anim_count = 0;
	}
	if (_anim_count % _qtree_update_frequency == 0) {
		_qtree->update();
	}
	// pour ne pas se faire en meme temps que qtree->update
	if (_anim_count % _eye_dist_update_frequency == _qtree_update_frequency / 2) {
		for (auto & obj : _objects) {
			pt_2d c = obj->_aabb->center();
			obj->_eye_dist = (c.x - _view_system->_eye.x) * (c.x - _view_system->_eye.x) + (c.y - _view_system->_eye.y) * (c.y - _view_system->_eye.y);
		}
	}

	std::vector<SceneObject *> intersecting_objects;

	for (auto & obj : _objects) {
		obj->_visible = false;
	}
	_qtree->query(_visibility_test, intersecting_objects);
	for (auto & obj : intersecting_objects) {
		if (_eye_dist_max < 0.0 || obj->_eye_dist < _eye_dist_max) {
			obj->_visible = true;
		}
	}

	if (verbose) {
		std::cout << intersecting_objects.size() << " / " << _objects.size() << "\n";
	}
}

