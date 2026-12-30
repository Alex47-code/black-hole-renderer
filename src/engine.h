#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <string>

struct engine {
	int width;
	int height;
	bool running;
	GLFWwindow* window;

	int init(int w, int h, std::string name);

	void run();
	void update();
	void draw();


};


