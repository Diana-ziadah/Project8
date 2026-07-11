#include <iostream>
#include <string>
#include <sstream>
#include <iomanip>
#include <algorithm>
#include <cmath>

#define GLEW_STATIC
#include <GL/glew.h>
#include <GLFW/glfw3.h>

const unsigned int SCR_WIDTH = 800;
const unsigned int SCR_HEIGHT = 600;

const char* vertexShaderSource = R"(
#version 330 core

layout (location = 0) in vec3 aPos;

uniform vec2 uOffset;
uniform vec2 uScale;

void main()
{
    vec2 finalPosition = aPos.xy * uScale + uOffset;
    gl_Position = vec4(finalPosition, aPos.z, 1.0);
}
)";

const char* fragmentShaderSource = R"(
#version 330 core

out vec4 FragColor;

uniform vec4 uColor;

void main()
{
    FragColor = uColor;
}
)";

const float LEFT_PADDLE_X = -0.9f;
const float RIGHT_PADDLE_X = 0.9f;

float paddleHeight = 0.30f;
float paddleWidth = 0.05f;
float ballSize = 0.04f;

float paddleLeftY = 0.0f;
float paddleRightY = 0.0f;
float paddleSpeed = 1.2f;

float ballX = 0.0f;
float ballY = 0.0f;

float ballVelocityX = 0.75f;
float ballVelocityY = 0.48f;

float speedMultiplier = 1.0f;

const float MIN_SPEED_MULTIPLIER = 0.4f;
const float MAX_SPEED_MULTIPLIER = 3.0f;

int leftScore = 0;
int rightScore = 0;

bool isWireframe = false;
bool spaceWasPressed = false;
bool increaseWasPressed = false;
bool decreaseWasPressed = false;
bool resetWasPressed = false;

float clampValue(float value, float minimum, float maximum)
{
    return std::max(minimum, std::min(value, maximum));
}

void framebufferSizeCallback(GLFWwindow* window, int width, int height)
{
    glViewport(0, 0, width, height);
}

void resetBall(float direction)
{
    ballX = 0.0f;
    ballY = 0.0f;

    ballVelocityX = 0.75f * direction;
    ballVelocityY *= -1.0f;

    if (std::abs(ballVelocityY) < 0.35f)
        ballVelocityY = 0.48f;
}

void updateWindowTitle(GLFWwindow* window)
{
    std::ostringstream title;

    title << "Pong Game | Score: "
        << leftScore << " - " << rightScore
        << " | Speed: x"
        << std::fixed << std::setprecision(1)
        << speedMultiplier
        << " | +/- Speed | R Reset";

    glfwSetWindowTitle(window, title.str().c_str());
}

void processInput(GLFWwindow* window, float deltaTime)
{
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    float paddleMovement = paddleSpeed * deltaTime;

    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
        paddleLeftY += paddleMovement;

    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
        paddleLeftY -= paddleMovement;

    if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS)
        paddleRightY += paddleMovement;

    if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS)
        paddleRightY -= paddleMovement;

    float paddleLimit = 1.0f - paddleHeight / 2.0f;

    paddleLeftY = clampValue(
        paddleLeftY,
        -paddleLimit,
        paddleLimit
    );

    paddleRightY = clampValue(
        paddleRightY,
        -paddleLimit,
        paddleLimit
    );

    bool increasePressed =
        glfwGetKey(window, GLFW_KEY_EQUAL) == GLFW_PRESS ||
        glfwGetKey(window, GLFW_KEY_KP_ADD) == GLFW_PRESS;

    if (increasePressed && !increaseWasPressed)
    {
        speedMultiplier += 0.2f;

        speedMultiplier = clampValue(
            speedMultiplier,
            MIN_SPEED_MULTIPLIER,
            MAX_SPEED_MULTIPLIER
        );
    }

    increaseWasPressed = increasePressed;

    bool decreasePressed =
        glfwGetKey(window, GLFW_KEY_MINUS) == GLFW_PRESS ||
        glfwGetKey(window, GLFW_KEY_KP_SUBTRACT) == GLFW_PRESS;

    if (decreasePressed && !decreaseWasPressed)
    {
        speedMultiplier -= 0.2f;

        speedMultiplier = clampValue(
            speedMultiplier,
            MIN_SPEED_MULTIPLIER,
            MAX_SPEED_MULTIPLIER
        );
    }

    decreaseWasPressed = decreasePressed;

    bool spacePressed =
        glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS;

    if (spacePressed && !spaceWasPressed)
        isWireframe = !isWireframe;

    spaceWasPressed = spacePressed;

    bool resetPressed =
        glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS;

    if (resetPressed && !resetWasPressed)
    {
        leftScore = 0;
        rightScore = 0;
        speedMultiplier = 1.0f;
        paddleLeftY = 0.0f;
        paddleRightY = 0.0f;
        resetBall(1.0f);
    }

    resetWasPressed = resetPressed;
}

bool checkShaderCompilation(unsigned int shader, const char* shaderName)
{
    int success;
    char infoLog[1024];

    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);

    if (!success)
    {
        glGetShaderInfoLog(shader, 1024, nullptr, infoLog);

        std::cerr
            << "Shader compilation error in "
            << shaderName
            << ":\n"
            << infoLog
            << std::endl;

        return false;
    }

    return true;
}

bool checkProgramLinking(unsigned int program)
{
    int success;
    char infoLog[1024];

    glGetProgramiv(program, GL_LINK_STATUS, &success);

    if (!success)
    {
        glGetProgramInfoLog(program, 1024, nullptr, infoLog);

        std::cerr
            << "Shader program linking error:\n"
            << infoLog
            << std::endl;

        return false;
    }

    return true;
}

void drawRectangle(
    unsigned int VAO,
    int offsetLocation,
    int scaleLocation,
    int colorLocation,
    float x,
    float y,
    float width,
    float height,
    float red,
    float green,
    float blue
)
{
    glBindVertexArray(VAO);

    glUniform2f(offsetLocation, x, y);
    glUniform2f(scaleLocation, width, height);
    glUniform4f(colorLocation, red, green, blue, 1.0f);

    glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, nullptr);
}

void drawDigit(
    int digit,
    float centerX,
    float centerY,
    float size,
    unsigned int VAO,
    int offsetLocation,
    int scaleLocation,
    int colorLocation,
    float red,
    float green,
    float blue
)
{
    static const bool digitSegments[10][7] =
    {
        {1, 1, 1, 1, 1, 1, 0},
        {0, 1, 1, 0, 0, 0, 0},
        {1, 1, 0, 1, 1, 0, 1},
        {1, 1, 1, 1, 0, 0, 1},
        {0, 1, 1, 0, 0, 1, 1},
        {1, 0, 1, 1, 0, 1, 1},
        {1, 0, 1, 1, 1, 1, 1},
        {1, 1, 1, 0, 0, 0, 0},
        {1, 1, 1, 1, 1, 1, 1},
        {1, 1, 1, 1, 0, 1, 1}
    };

    if (digit < 0 || digit > 9)
        return;

    float digitWidth = 0.11f * size;
    float digitHeight = 0.20f * size;
    float thickness = 0.018f * size;

    float topY = centerY + digitHeight / 2.0f;
    float bottomY = centerY - digitHeight / 2.0f;

    float upperY = centerY + digitHeight / 4.0f;
    float lowerY = centerY - digitHeight / 4.0f;

    float leftX = centerX - digitWidth / 2.0f;
    float rightX = centerX + digitWidth / 2.0f;

    if (digitSegments[digit][0])
    {
        drawRectangle(
            VAO, offsetLocation, scaleLocation, colorLocation,
            centerX, topY,
            digitWidth, thickness,
            red, green, blue
        );
    }

    if (digitSegments[digit][1])
    {
        drawRectangle(
            VAO, offsetLocation, scaleLocation, colorLocation,
            rightX, upperY,
            thickness, digitHeight / 2.0f,
            red, green, blue
        );
    }

    if (digitSegments[digit][2])
    {
        drawRectangle(
            VAO, offsetLocation, scaleLocation, colorLocation,
            rightX, lowerY,
            thickness, digitHeight / 2.0f,
            red, green, blue
        );
    }

    if (digitSegments[digit][3])
    {
        drawRectangle(
            VAO, offsetLocation, scaleLocation, colorLocation,
            centerX, bottomY,
            digitWidth, thickness,
            red, green, blue
        );
    }

    if (digitSegments[digit][4])
    {
        drawRectangle(
            VAO, offsetLocation, scaleLocation, colorLocation,
            leftX, lowerY,
            thickness, digitHeight / 2.0f,
            red, green, blue
        );
    }

    if (digitSegments[digit][5])
    {
        drawRectangle(
            VAO, offsetLocation, scaleLocation, colorLocation,
            leftX, upperY,
            thickness, digitHeight / 2.0f,
            red, green, blue
        );
    }

    if (digitSegments[digit][6])
    {
        drawRectangle(
            VAO, offsetLocation, scaleLocation, colorLocation,
            centerX, centerY,
            digitWidth, thickness,
            red, green, blue
        );
    }
}

void drawNumber(
    int number,
    float centerX,
    float centerY,
    float size,
    unsigned int VAO,
    int offsetLocation,
    int scaleLocation,
    int colorLocation,
    float red,
    float green,
    float blue
)
{
    std::string numberText = std::to_string(number);

    float spacing = 0.15f * size;

    float startX =
        centerX -
        (static_cast<float>(numberText.length()) - 1.0f) *
        spacing / 2.0f;

    for (size_t i = 0; i < numberText.length(); i++)
    {
        int digit = numberText[i] - '0';

        drawDigit(
            digit,
            startX + static_cast<float>(i) * spacing,
            centerY,
            size,
            VAO,
            offsetLocation,
            scaleLocation,
            colorLocation,
            red,
            green,
            blue
        );
    }
}

int main()
{
    if (!glfwInit())
    {
        std::cerr << "Failed to initialize GLFW." << std::endl;
        return -1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(
        GLFW_OPENGL_PROFILE,
        GLFW_OPENGL_CORE_PROFILE
    );

    GLFWwindow* window = glfwCreateWindow(
        SCR_WIDTH,
        SCR_HEIGHT,
        "Pong Game",
        nullptr,
        nullptr
    );

    if (!window)
    {
        std::cerr << "Failed to create GLFW window." << std::endl;
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);

    glfwSetFramebufferSizeCallback(
        window,
        framebufferSizeCallback
    );

    glfwSwapInterval(1);

    glewExperimental = GL_TRUE;

    if (glewInit() != GLEW_OK)
    {
        std::cerr << "Failed to initialize GLEW." << std::endl;
        glfwTerminate();
        return -1;
    }

    unsigned int vertexShader =
        glCreateShader(GL_VERTEX_SHADER);

    glShaderSource(
        vertexShader,
        1,
        &vertexShaderSource,
        nullptr
    );

    glCompileShader(vertexShader);

    if (!checkShaderCompilation(vertexShader, "Vertex Shader"))
    {
        glfwTerminate();
        return -1;
    }

    unsigned int fragmentShader =
        glCreateShader(GL_FRAGMENT_SHADER);

    glShaderSource(
        fragmentShader,
        1,
        &fragmentShaderSource,
        nullptr
    );

    glCompileShader(fragmentShader);

    if (!checkShaderCompilation(fragmentShader, "Fragment Shader"))
    {
        glfwTerminate();
        return -1;
    }

    unsigned int shaderProgram = glCreateProgram();

    glAttachShader(shaderProgram, vertexShader);
    glAttachShader(shaderProgram, fragmentShader);

    glLinkProgram(shaderProgram);

    if (!checkProgramLinking(shaderProgram))
    {
        glfwTerminate();
        return -1;
    }

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    float vertices[] =
    {
        -0.5f, -0.5f, 0.0f,
         0.5f, -0.5f, 0.0f,
         0.5f,  0.5f, 0.0f,
        -0.5f,  0.5f, 0.0f
    };

    unsigned int indices[] =
    {
        0, 1, 2,
        2, 3, 0
    };

    unsigned int VAO;
    unsigned int VBO;
    unsigned int EBO;

    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glGenBuffers(1, &EBO);

    glBindVertexArray(VAO);

    glBindBuffer(GL_ARRAY_BUFFER, VBO);

    glBufferData(
        GL_ARRAY_BUFFER,
        sizeof(vertices),
        vertices,
        GL_STATIC_DRAW
    );

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);

    glBufferData(
        GL_ELEMENT_ARRAY_BUFFER,
        sizeof(indices),
        indices,
        GL_STATIC_DRAW
    );

    glVertexAttribPointer(
        0,
        3,
        GL_FLOAT,
        GL_FALSE,
        3 * sizeof(float),
        reinterpret_cast<void*>(0)
    );

    glEnableVertexAttribArray(0);

    int offsetLocation =
        glGetUniformLocation(shaderProgram, "uOffset");

    int scaleLocation =
        glGetUniformLocation(shaderProgram, "uScale");

    int colorLocation =
        glGetUniformLocation(shaderProgram, "uColor");

    float lastFrame =
        static_cast<float>(glfwGetTime());

    while (!glfwWindowShouldClose(window))
    {
        float currentFrame =
            static_cast<float>(glfwGetTime());

        float deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        deltaTime = std::min(deltaTime, 0.05f);

        processInput(window, deltaTime);

        ballX +=
            ballVelocityX *
            speedMultiplier *
            deltaTime;

        ballY +=
            ballVelocityY *
            speedMultiplier *
            deltaTime;

        if (ballY + ballSize / 2.0f >= 1.0f)
        {
            ballY = 1.0f - ballSize / 2.0f;
            ballVelocityY = -std::abs(ballVelocityY);
        }

        if (ballY - ballSize / 2.0f <= -1.0f)
        {
            ballY = -1.0f + ballSize / 2.0f;
            ballVelocityY = std::abs(ballVelocityY);
        }

        float ballLeft = ballX - ballSize / 2.0f;
        float ballRight = ballX + ballSize / 2.0f;
        float ballTop = ballY + ballSize / 2.0f;
        float ballBottom = ballY - ballSize / 2.0f;

        float leftPaddleLeft =
            LEFT_PADDLE_X - paddleWidth / 2.0f;

        float leftPaddleRight =
            LEFT_PADDLE_X + paddleWidth / 2.0f;

        float leftPaddleTop =
            paddleLeftY + paddleHeight / 2.0f;

        float leftPaddleBottom =
            paddleLeftY - paddleHeight / 2.0f;

        if (
            ballVelocityX < 0.0f &&
            ballLeft <= leftPaddleRight &&
            ballRight >= leftPaddleLeft &&
            ballBottom <= leftPaddleTop &&
            ballTop >= leftPaddleBottom
            )
        {
            ballX =
                leftPaddleRight +
                ballSize / 2.0f;

            ballVelocityX =
                std::min(
                    std::abs(ballVelocityX) * 1.05f,
                    1.6f
                );

            float hitPosition =
                (ballY - paddleLeftY) /
                (paddleHeight / 2.0f);

            ballVelocityY += hitPosition * 0.18f;

            ballVelocityY = clampValue(
                ballVelocityY,
                -1.2f,
                1.2f
            );
        }

        float rightPaddleLeft =
            RIGHT_PADDLE_X - paddleWidth / 2.0f;

        float rightPaddleRight =
            RIGHT_PADDLE_X + paddleWidth / 2.0f;

        float rightPaddleTop =
            paddleRightY + paddleHeight / 2.0f;

        float rightPaddleBottom =
            paddleRightY - paddleHeight / 2.0f;

        if (
            ballVelocityX > 0.0f &&
            ballRight >= rightPaddleLeft &&
            ballLeft <= rightPaddleRight &&
            ballBottom <= rightPaddleTop &&
            ballTop >= rightPaddleBottom
            )
        {
            ballX =
                rightPaddleLeft -
                ballSize / 2.0f;

            ballVelocityX =
                -std::min(
                    std::abs(ballVelocityX) * 1.05f,
                    1.6f
                );

            float hitPosition =
                (ballY - paddleRightY) /
                (paddleHeight / 2.0f);

            ballVelocityY += hitPosition * 0.18f;

            ballVelocityY = clampValue(
                ballVelocityY,
                -1.2f,
                1.2f
            );
        }

        if (ballX - ballSize / 2.0f > 1.0f)
        {
            leftScore++;
            resetBall(1.0f);
        }

        if (ballX + ballSize / 2.0f < -1.0f)
        {
            rightScore++;
            resetBall(-1.0f);
        }

        updateWindowTitle(window);

        glClearColor(
            0.08f,
            0.08f,
            0.10f,
            1.0f
        );

        glClear(GL_COLOR_BUFFER_BIT);

        if (isWireframe)
        {
            glPolygonMode(
                GL_FRONT_AND_BACK,
                GL_LINE
            );
        }
        else
        {
            glPolygonMode(
                GL_FRONT_AND_BACK,
                GL_FILL
            );
        }

        glUseProgram(shaderProgram);

        for (int i = 0; i < 12; i++)
        {
            float lineY = -0.92f + i * 0.17f;

            drawRectangle(
                VAO,
                offsetLocation,
                scaleLocation,
                colorLocation,
                0.0f,
                lineY,
                0.012f,
                0.09f,
                0.45f,
                0.45f,
                0.45f
            );
        }

        drawNumber(
            leftScore,
            -0.18f,
            0.78f,
            1.0f,
            VAO,
            offsetLocation,
            scaleLocation,
            colorLocation,
            1.0f,
            0.5f,
            0.2f
        );

        drawNumber(
            rightScore,
            0.18f,
            0.78f,
            1.0f,
            VAO,
            offsetLocation,
            scaleLocation,
            colorLocation,
            0.2f,
            0.5f,
            1.0f
        );

        drawRectangle(
            VAO,
            offsetLocation,
            scaleLocation,
            colorLocation,
            LEFT_PADDLE_X,
            paddleLeftY,
            paddleWidth,
            paddleHeight,
            1.0f,
            0.5f,
            0.2f
        );

        drawRectangle(
            VAO,
            offsetLocation,
            scaleLocation,
            colorLocation,
            RIGHT_PADDLE_X,
            paddleRightY,
            paddleWidth,
            paddleHeight,
            0.2f,
            0.5f,
            1.0f
        );

        drawRectangle(
            VAO,
            offsetLocation,
            scaleLocation,
            colorLocation,
            ballX,
            ballY,
            ballSize,
            ballSize,
            1.0f,
            1.0f,
            1.0f
        );

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO);
    glDeleteBuffers(1, &EBO);
    glDeleteProgram(shaderProgram);

    glfwTerminate();

    return 0;
}
