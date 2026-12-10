#ifndef QUADTREE_H
#define QUADTREE_H

#include <vector>
#include <array>
#include <functional>

#include "typedefs.h"
#include "bbox_2d.h"
#include "geom_2d.h"


//typedef std::function<bool (AABB_2D *)> inter_function_type;


template <class T>
struct QuadTree;


template <class T>
struct QuadTreeEntry {
	QuadTreeEntry();
	QuadTreeEntry(AABB_2D * aabb);
	~QuadTreeEntry();


	AABB_2D * _aabb;
	QuadTree<T> * _tree; // inutilisé pour l'instant mais pourra être utile pour les tests de collision ?
	bool _remove;
};


template <class T>
struct QuadTree {
	QuadTree();
	QuadTree(uint capacity, AABB_2D * aabb, QuadTree * parent = NULL);
	~QuadTree();
	void subdivide();
	bool insert(QuadTreeEntry<T> * data);
	void query(AABB_2D * aabb, std::vector<QuadTreeEntry<T> *> & out);
	//void query(const inter_function_type & f, std::vector<QuadTreeEntry *> & out);
	void query(const T & f, std::vector<QuadTreeEntry<T> *> & out);
	void update();


	uint _capacity;
	AABB_2D * _aabb;
	std::array<QuadTree<T> *, 4> _children;
	QuadTree * _parent;
	std::vector<QuadTreeEntry<T> *> _data;
	bool _divided;
};


// -----------------------------------------------------------------------------------------------------
template <class T>
QuadTreeEntry<T>::QuadTreeEntry() {

}


template <class T>
QuadTreeEntry<T>::QuadTreeEntry(AABB_2D * aabb) : _aabb(aabb), _tree(NULL), _remove(false) {

}


template <class T>
QuadTreeEntry<T>::~QuadTreeEntry() {

}


template <class T>
QuadTree<T>::QuadTree(){

}


template <class T>
QuadTree<T>::QuadTree(uint capacity, AABB_2D * aabb, QuadTree * parent) : _capacity(capacity), _aabb(aabb), _parent(parent), _divided(false) {
	for (auto & child : _children) {
		child = NULL;
	}
}


template <class T>
QuadTree<T>::~QuadTree(){
	for (auto & child : _children) {
		delete child;
	}
	delete _aabb;
	_data.clear();
}


template <class T>
void QuadTree<T>::subdivide() {
	AABB_2D * aabb_sw = new AABB_2D(_aabb->_pos, _aabb->_size * 0.5);
	_children[0] = new QuadTree(_capacity, aabb_sw, this);

	AABB_2D * aabb_se = new AABB_2D(_aabb->_pos + pt_2d(_aabb->_size.x * 0.5, 0.0), _aabb->_size * 0.5);
	_children[1] = new QuadTree(_capacity, aabb_se, this);

	AABB_2D * aabb_nw = new AABB_2D(_aabb->_pos + pt_2d(0.0, _aabb->_size.y * 0.5), _aabb->_size * 0.5);
	_children[2] = new QuadTree(_capacity, aabb_nw, this);

	AABB_2D * aabb_ne = new AABB_2D(_aabb->_pos + _aabb->_size * 0.5, _aabb->_size * 0.5);
	_children[3] = new QuadTree(_capacity, aabb_ne, this);

	_divided = true;
}


template <class T>
bool QuadTree<T>::insert(QuadTreeEntry<T> * data) {
	if (!aabb2d_intersects_aabb2d(_aabb, data->_aabb)) {
		return false;
	}

	if (_data.size() < _capacity) {
		_data.push_back(data);
		data->_tree = this;
		return true;
	}

	if (!_divided) {
		subdivide();
	}

	for (auto & child : _children) {
		if (child->insert(data)) {
			return true;
		}
	}

	// ne devrait pas arriver
	return false;
}


template <class T>
void QuadTree<T>::query(AABB_2D * aabb, std::vector<QuadTreeEntry<T> *> & out) {
	if (!aabb2d_intersects_aabb2d(_aabb, aabb)) {
		return;
	}

	for (auto & d : _data) {
		if (aabb2d_intersects_aabb2d(d->_aabb, aabb)) {
			out.push_back(d);
		}
	}

	if (_divided) {
		for (auto & child : _children) {
			child->query(aabb, out);
		}
	}
}


template <class T>
void QuadTree<T>::query(const T & f, std::vector<QuadTreeEntry<T> *> & out) {
	if (!f(_aabb)) {
		return;
	}

	for (auto & d : _data) {
		if (f(d->_aabb)) {
			out.push_back(d);
		}
	}

	if (_divided) {
		for (auto & child : _children) {
			child->query(f, out);
		}
	}
}


template <class T>
void QuadTree<T>::update() {
	for (auto & d : _data) {
		if (!aabb2d_intersects_aabb2d(d->_aabb, _aabb)) {
			d->_remove = true;
			// https://gamedev.stackexchange.com/questions/20607/quad-tree-with-a-lot-of-moving-objects
			QuadTree * qtree = this;
			while (true) {
				qtree = qtree->_parent;
				if (qtree == NULL) {
					std::cerr << "QuadTree update() error\n";
					break;
				}
				if (qtree->insert(d)) {
					break;
				}
			}
		}
	}
	
	_data.erase(std::remove_if(_data.begin(), _data.end(), [](QuadTreeEntry<T> * entry) {
		return entry->_remove;
	}), _data.end());

	if (_divided) {
		for (auto & child : _children) {
			child->update();
		}
	}
}


#endif
