#ifndef XBOX_GL_H__
#define XBOX_GL_H__
bool xboxGlInit(int width, int height);
void xboxGlSwap();
/// Bytes of vertex memory in use / total (0/0 on the PC test build)
void xboxGlMemory(int* used, int* total);
#endif
