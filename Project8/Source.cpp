#include <iostream>
#include <vector>
#include <cmath>

#define GLEW_STATIC
#include <GL/glew.h>
#include <GLFW/glfw3.h>


const unsigned int SCR_WIDTH = 800;
const unsigned int SCR_HEIGHT = 600;
 

const char* vertexShaderSource = "#version 330 core\n"
"layout (location = 0) in vec3 aPos;\n"
"uniform vec2 uOffset;\n" 
"void main() {\n"
"   gl_Position = vec4(aPos.x + uOffset.x, aPos.y + uOffset.y, aPos.z, 1.0);\n"
"}\n";

const char* fragmentShaderSource = "#version 330 core\n"
"out vec4 FragColor;\n"
"uniform vec4 uColor;\n" 
"void main() {\n"
"   FragColor = uColor;\n"
"}\n";


float paddleHeight = 0.3f;
float paddleWidth = 0.05f;
float ballSize = 0.03f;

float paddleLeftY = 0.0f;
float paddleRightY = 0.0f;
float paddleSpeed = 0.02f;

float ballX = 0.0f, ballY = 0.0f;
float ballDX = 0.01f, ballDY = 0.007f;

bool isWireframe = false;

void processInput(GLFWwindow* window) {
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS && paddleLeftY + paddleHeight / 2 < 1.0f)
        paddleLeftY += paddleSpeed;
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS && paddleLeftY - paddleHeight / 2 > -1.0f)
        paddleLeftY -= paddleSpeed;
     

    if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS && paddleRightY + paddleHeight / 2 < 1.0f)
        paddleRightY += paddleSpeed;
    if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS && paddleRightY - paddleHeight / 2 > -1.0f)
        paddleRightY -= paddleSpeed;


    if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS)
        isWireframe = true;
    else
        isWireframe = false;
}

int main() {
    
    if (!glfwInit()) return -1;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "Pong Game - OpenGL Lab", NULL, NULL);
    if (!window) { glfwTerminate(); return -1; }
    glfwMakeContextCurrent(window);

    glewExperimental = GL_TRUE;
    if (glewInit() != GLEW_OK) return -1;


    unsigned int vertexShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertexShader, 1, &vertexShaderSource, NULL);
    glCompileShader(vertexShader);

    unsigned int fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragmentShader, 1, &fragmentShaderSource, NULL);
    glCompileShader(fragmentShader);

    unsigned int shaderProgram = glCreateProgram();
    glAttachShader(shaderProgram, vertexShader);
    glAttachShader(shaderProgram, fragmentShader);
    glLinkProgram(shaderProgram);
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);



    float vertices[] = {
        -paddleWidth / 2, -paddleHeight / 2, 0.0f,
         paddleWidth / 2, -paddleHeight / 2, 0.0f,
         paddleWidth / 2,  paddleHeight / 2, 0.0f,
        -paddleWidth / 2,  paddleHeight / 2, 0.0f
    };
    unsigned int indices[] = { 0, 1, 2, 2, 3, 0 };

    
    float ballVertices[] = {
        -ballSize / 2, -ballSize / 2, 0.0f,
         ballSize / 2, -ballSize / 2, 0.0f,
         ballSize / 2,  ballSize / 2, 0.0f,
        -ballSize / 2,  ballSize / 2, 0.0f
    };

    unsigned int VAO_Paddle, VBO_Paddle, EBO_Paddle;
    glGenVertexArrays(1, &VAO_Paddle);
    glGenBuffers(1, &VBO_Paddle);
    glGenBuffers(1, &EBO_Paddle);

    glBindVertexArray(VAO_Paddle);
    glBindBuffer(GL_ARRAY_BUFFER, VBO_Paddle);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO_Paddle);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    unsigned int VAO_Ball, VBO_Ball;
    glGenVertexArrays(1, &VAO_Ball);
    glGenBuffers(1, &VBO_Ball);
    glBindVertexArray(VAO_Ball);
    glBindBuffer(GL_ARRAY_BUFFER, VBO_Ball);
    glBufferData(GL_ARRAY_BUFFER, sizeof(ballVertices), ballVertices, GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO_Paddle); 
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    
    while (!glfwWindowShouldClose(window)) {
        processInput(window);


        ballX += ballDX;
        ballY += ballDY;


        if (ballY + ballSize / 2 > 1.0f || ballY - ballSize / 2 < -1.0f) ballDY *= -1.0f;

        
        if (ballX - ballSize / 2 < -0.9f + paddleWidth / 2 && ballY < paddleLeftY + paddleHeight / 2 && ballY > paddleLeftY - paddleHeight / 2) {
            ballDX *= -1.05f; 
        }
      
        if (ballX + ballSize / 2 > 0.9f - paddleWidth / 2 && ballY < paddleRightY + paddleHeight / 2 && ballY > paddleRightY - paddleHeight / 2) {
            ballDX *= -1.05f;
        }


        if (std::abs(ballX) > 1.1f) { ballX = 0; ballY = 0; ballDX = 0.01f * (ballX > 0 ? -1 : 1); }

        
        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        if (isWireframe) glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
        else glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

        glUseProgram(shaderProgram);
        int offsetLoc = glGetUniformLocation(shaderProgram, "uOffset");
        int colorLoc = glGetUniformLocation(shaderProgram, "uColor");

        
        glBindVertexArray(VAO_Paddle);
        glUniform2f(offsetLoc, -0.9f, paddleLeftY);
        glUniform4f(colorLoc, 1.0f, 0.5f, 0.2f, 1.0f); 
        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);


        glUniform2f(offsetLoc, 0.9f, paddleRightY);
        glUniform4f(colorLoc, 0.2f, 0.5f, 1.0f, 1.0f); 
        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);


        glBindVertexArray(VAO_Ball);
        glUniform2f(offsetLoc, ballX, ballY);
        glUniform4f(colorLoc, 1.0f, 1.0f, 1.0f, 1.0f); 
        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glDeleteVertexArrays(1, &VAO_Paddle);
    glDeleteVertexArrays(1, &VAO_Ball);
    glfwTerminate();
    return 0;
}
