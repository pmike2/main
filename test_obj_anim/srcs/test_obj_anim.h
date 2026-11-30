
#ifndef TEST_OBJ_ANIM_H
#define TEST_OBJ_ANIM_H

#include <string>
#include <vector>
#include <filesystem>
#include <iterator>

#include "json.hpp"

#include "obj_parser.h"
#include "gl_draw.h"
#include "repere.h"
#include "bbox.h"
#include "typedefs.h"
//#include "quadtree.h"
#include "scene_manager.h"

#include "animated_obj.h"


const glm::vec3 LIGHT_POSITION(100.0f, 0.0f, 0.0f);
const glm::vec3 LIGHT_COLOR(1.0f);

const uint TEXTURE_SIZE = 512;

const pt_2d PT_MIN(-100.0);
const pt_2d PT_MAX(100.0);


struct TestInstance : public AnimatedObjInstance, public SceneObject {
	TestInstance();
	TestInstance(AnimatedObjModel * model, pt_3d pos, time_point t, number angle, std::string action_name = "");
	~TestInstance();
	void set_angle(number angle);
	void anim_test(time_point t);


	number _angle;
	pt_2d _direction;
	number _velocity;
};


struct TestObjAnim {
	TestObjAnim();
	TestObjAnim(GLDrawManager * gl_draw_manager, ViewSystem * view_system, time_point t);
	~TestObjAnim();
	void add_model(fs json_path);
	AnimatedObjModel * get_model(std::string model_name);

	void anim(time_point t);

	void update_static_buffer(AnimatedObjModel * model);
	void update_dynamic_buffer(AnimatedObjModel * model);

	void draw();
	bool key_down(InputState * input_state, SDL_Keycode key, time_point t);

	
	GLDrawManager * _gl_draw_manager;
	ViewSystem * _view_system;
	SceneManager * _scene_manager;
	std::vector<AnimatedObjModel *> _models;
	std::vector<TestInstance *> _instances;
	bool _paused;
};


#endif
