#ifndef GLIHM_H
#define GLIHM_H

#include <vector>
#include <map>
#include <iostream>
#include <string>

#include <OpenGL/gl3.h>
#include <glm/glm.hpp>

#include "json.hpp"

#include "utility/typedefs.h"
#include "utility/input_state.h"
#include "utility/string.h"
#include "geometry/bbox_2d.h"
#include "geometry/geom_2d.h"
#include "opengl/gl_utils.h"
#include "opengl/gl_draw.h"


using json = nlohmann::json;


enum GL_IHM_GROUP_ORIENTATION {GL_IHM_HORIZONTAL, GL_IHM_VERTICAL};
enum GL_IHM_GROUP_TYPE {GL_IHM_BUTTON, GL_IHM_CHECKBOX, GL_IHM_RADIO, GL_IHM_SLIDER};


const number Z_IHM = 10.0;
const number ALPHA_ACTIVE = 1.0;
const number ALPHA_INACTIVE = 0.5;
const number SCREEN_LIMITS_MARGIN = 0.1;


void fill_aabb2d_data(AABB_2D * aabb, number alpha, uint texture_layer, float * data);


struct GLIHMGroup;

struct GLIHMElement {
	GLIHMElement();
	GLIHMElement(GLIHMGroup * group, std::string name, fs texture_path, pt_2d position, pt_2d size);
	virtual ~GLIHMElement();
	virtual void click(bool verbose, pt_2d pt) = 0;
	virtual void update_data() = 0;
	void set_active();
	void set_inactive();
	void set_callback(std::function<void(void)> active_callback, std::function<void(void)> inactive_callback = [](){});
	friend std::ostream & operator << (std::ostream & os, const GLIHMElement & e);


	GLIHMGroup * _group;
	std::string _name;
	fs _texture_path;
	uint _texture_layer;
	number _alpha;
	AABB_2D * _aabb;
	std::vector<GLIHMGroup *> _groups_visible;
	std::vector<GLIHMGroup *> _groups_invisible;
	bool _active;
	std::function<void(void)> _active_callback, _inactive_callback;
	SDL_Keycode _key;
	float * _data;
	uint _n_pts;
};


struct GLIHMButton : public GLIHMElement {
	GLIHMButton();
	GLIHMButton(GLIHMGroup * group, std::string name, fs texture_path, pt_2d position, pt_2d size);
	~GLIHMButton();
	void click(bool verbose, pt_2d pt);
	void update_data();


	//number _available_percent;
};


struct GLIHMCheckBox : public GLIHMElement {
	GLIHMCheckBox();
	GLIHMCheckBox(GLIHMGroup * group, std::string name, fs texture_path, pt_2d position, pt_2d size);
	~GLIHMCheckBox();
	void click(bool verbose, pt_2d pt);
	void update_data();


};


struct GLIHMRadio : public GLIHMElement {
	GLIHMRadio();
	GLIHMRadio(GLIHMGroup * group, std::string name, fs texture_path, pt_2d position, pt_2d size);
	~GLIHMRadio();
	void click(bool verbose, pt_2d pt);
	void update_data();


};


struct GLIHMSlider : public GLIHMElement {
	GLIHMSlider();
	GLIHMSlider(GLIHMGroup * group, std::string name, fs texture_path, pt_2d position, pt_2d size);
	~GLIHMSlider();
	void click(bool verbose, pt_2d pt);
	void update_data();


	number _value, _min_value, _max_value;
};


struct GLIHMGroup {
	GLIHMGroup();
	GLIHMGroup(std::string name, GL_IHM_GROUP_TYPE type, GL_IHM_GROUP_ORIENTATION orientation, pt_2d position, pt_2d element_size, number margin);
	~GLIHMGroup();
	pt_2d next_element_position();
	GLIHMElement * add_element(std::string name, std::string texture_path);
	void set_visible();
	void set_invisible();
	friend std::ostream & operator << (std::ostream & os, const GLIHMGroup & g);


	std::string _name;
	std::vector<GLIHMElement *> _elements;
	GL_IHM_GROUP_TYPE _type;
	GL_IHM_GROUP_ORIENTATION _orientation;
	pt_2d _position;
	pt_2d _element_size;
	number _margin;
	bool _visible;
};


struct GLIHM {
	GLIHM();
	GLIHM(GLDrawManager * gl_draw_manager, ScreenGL * screengl, fs json_path);
	~GLIHM();
	pt_2d parse_json_position(json json_position, number default_group_margin, pt_2d element_size);
	GLIHMGroup * add_group(std::string name, GL_IHM_GROUP_TYPE type, GL_IHM_GROUP_ORIENTATION orientation, pt_2d position, pt_2d element_size, number margin);
	GLIHMGroup * get_group(std::string name);
	GLIHMElement * get_element(std::string group_name, std::string element_name);
	void all_callbacks();
	void update();
	void draw();
	void anim(time_point t);
	bool mouse_button_down(InputState * input_state, time_point t);
	bool mouse_motion(InputState * input_state, time_point t);
	bool key_down(InputState * input_state, SDL_Keycode key, time_point t);
	friend std::ostream & operator << (std::ostream & os, const GLIHM & ihm);


	GLDrawManager * _gl_draw_manager;
	ScreenGL * _screengl;
	std::vector<GLIHMGroup *> _groups;
	mat_4d _camera2clip;
	bool _verbose;
	time_point _current_t;
};


#endif
