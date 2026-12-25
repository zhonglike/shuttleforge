#include "scripting.h"
#include <cstdio>
#ifdef SHUTTLEFORGE_CUT_PYTHON
#include <Python.h>
// 引擎 API（由 engine.cpp 实现）
extern "C" {
void api_log(const char* msg);
void api_dig(float x, float z, float depth);
int api_tree_count();
float api_terrain_h(float x, float z);
void api_set_time(float hour);
float api_get_time();
}
static PyObject* py_log(PyObject*, PyObject* args){
  const char* m; if(!PyArg_ParseTuple(args,"s",&m))return nullptr;
  api_log(m); Py_RETURN_NONE;
}
static PyObject* py_dig(PyObject*, PyObject* args){
  float x,z,d; if(!PyArg_ParseTuple(args,"fff",&x,&z,&d))return nullptr;
  api_dig(x,z,d); Py_RETURN_NONE;
}
static PyObject* py_tree_count(PyObject*, PyObject*){
  return PyLong_FromLong(api_tree_count());
}
static PyObject* py_terrain_h(PyObject*, PyObject* args){
  float x,z; if(!PyArg_ParseTuple(args,"ff",&x,&z))return nullptr;
  return PyFloat_FromDouble(api_terrain_h(x,z));
}
static PyObject* py_set_time(PyObject*, PyObject* args){
  float h; if(!PyArg_ParseTuple(args,"f",&h))return nullptr;
  api_set_time(h); Py_RETURN_NONE;
}
static PyObject* py_get_time(PyObject*, PyObject*){
  return PyFloat_FromDouble(api_get_time());
}
static PyMethodDef kMethods[]={
  {"log",py_log,METH_VARARGS,"shuttleforge-cut.log(msg) 打印到引擎日志"},
  {"dig",py_dig,METH_VARARGS,"shuttleforge-cut.dig(x,z,depth) 在世界坐标挖/填土"},
  {"tree_count",py_tree_count,METH_NOARGS,"shuttleforge-cut.tree_count() 实体树数量"},
  {"terrain_h",py_terrain_h,METH_VARARGS,"shuttleforge-cut.terrain_h(x,z) 地形高度"},
  {"set_time",py_set_time,METH_VARARGS,"shuttleforge-cut.set_time(hour) 设置游戏时间(0-24)"},
  {"get_time",py_get_time,METH_NOARGS,"shuttleforge-cut.get_time() 当前游戏时间"},
  {nullptr,nullptr,0,nullptr}
};
static PyModuleDef kModule={PyModuleDef_HEAD_INIT,"shuttleforge-cut",
  "Shuttleforge-cut-1224bC Python API",-1,kMethods,nullptr,nullptr,nullptr,nullptr};
static PyObject* PyInit_shuttleforge-cut(){return PyModule_Create(&kModule);}
static PyObject* g_update_fn=nullptr;
void scripting_init(){
  PyImport_AppendInittab("shuttleforge-cut",&PyInit_shuttleforge-cut);
  Py_Initialize();
  FILE* f=fopen("scripts/main.py","r");
  if(!f){printf("[python] scripts/main.py 不存在，跳过\n");return;}
  PyRun_SimpleFile(f,"scripts/main.py");
  fclose(f);
  PyObject* main_mod=PyImport_AddModule("__main__");
  if(main_mod){
    PyObject* dict=PyModule_GetDict(main_mod);
    PyObject* fn=PyDict_GetItemString(dict,"update");
    if(fn&&PyCallable_Check(fn)){g_update_fn=fn;Py_INCREF(fn);}
  }
  printf("[python] 脚本层就绪，update=%s\n",g_update_fn?"有":"无");
}
void scripting_update(float dt){
  if(!g_update_fn)return;
  PyObject* r=PyObject_CallFunction(g_update_fn,"f",(double)dt);
  if(!r){PyErr_Print();g_update_fn=nullptr;}
  else Py_DECREF(r);
}
#else
void scripting_init(){printf("[python] 未编译 Python 支持\n");}
void scripting_update(float){}
#endif
