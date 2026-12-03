#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include <cmath>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <algorithm>
#include <vector>
#include <array>

namespace {
glm::vec3 cameraPos   = glm::vec3(0.0f, 0.0f,  3.0f);
glm::vec3 cameraFront = glm::vec3(0.0f, 0.0f, -1.0f);
glm::vec3 up = glm::vec3(0.0f, 1.0f,  0.0f);
glm::vec3 cameraRight = glm::vec3(0.0f);
glm::vec3 POI = glm::vec3(0.0f, 0.0f, 0.0f);
glm::vec3 viewDir = glm::vec3(0.0f,0.0f,1.0f);
glm::vec2 mouseDelta = glm::vec2(0.0f,0.0f);
float viewAnglex = 0;
float viewAngley = 0;

double lastX = 400, lastY = 300;
double posx, posy;
bool dragging;
const float sensitivity = 0.015f;
float aspect = 800.0f/600.0f;


float precision;
int numPoints;
float xRange[2];
float yRange[2];
float zRange[2];
float meshColor[4] = {1.0f, 1.0f, 1.0f, 0.5f};
float bgColor[4] = {0.0f,0.0f,0.0f,1.0f};
std::vector<std::vector<float>> mesh;
std::vector<std::vector<std::array<float,2>>> meshCoords;
std::vector<uint32_t> indices;

float radius;

float zMin;
float zMax;
bool zRangeSet;

// SHADERS SOURCE CODE
const char *vertexShaderSource =
    "#version 460 core\n"
    "layout (location = 0) in vec3 aPos;\n"
    "layout (location = 1) in vec4 aColor;\n"
    "\n"
    "out vec4 color;\n"
    "out vec3 vViewPos;\n"
    "\n"
    "uniform mat4 model;\n"
    "uniform mat4 view;\n"
    "uniform mat4 projection;\n"
    "\n"
    "void main(){\n"
    "    mat4 viewmodel = view * model;\n"
    "    color = aColor;\n"
    "\n"
    "    vec4 viewPos = viewmodel * vec4(aPos, 1.0);\n"
    "    vViewPos = viewPos.xyz;\n"
    "    gl_Position = projection * viewmodel * vec4(aPos, 1.0f);\n"
    "} \n";

const char *fragmentShaderSource =
    "#version 330 core\n"
    "out vec4 FragColor;\n"
    "\n"
    "in vec4 color;\n"
    "in vec3 vViewPos;\n"
    "\n"
    "uniform mat4 view;\n"
    "\n"
    "void main(){\n"
    "    vec3 n = normalize(cross(dFdx(vViewPos), dFdy(vViewPos)));\n"
    "    vec3 upView = normalize(mat3(view) * vec3(0.0, 1.0, 0.0));\n"
    "    float t = abs(dot(n, upView));\n"
    "    vec3 light = mix(vec3(0.2), vec3(1.0), t);\n"
    "    FragColor = vec4(vec3(color.xyz) * light, color.w);\n"
    "}\n";

const char *vertexShaderSourceWire =
    "#version 330 core\n"
    "layout (location = 0) in vec3 aPos;\n"
    "layout (location = 1) in vec4 aColor;\n"
    "\n"
    "out vec4 color;\n"
    "\n"
    "uniform mat4 model;\n"
    "uniform mat4 view;\n"
    "uniform mat4 projection;\n"
    "\n"
    "void main(){\n"
    "    color = aColor;\n"
    "    gl_Position = projection * view * model * vec4(aPos, 1.0f);\n"
    "} \n";

const char *fragmentShaderSourceWire =
    "#version 460 core\n"
    "out vec4 FragColor;\n"
    "in vec4 color;\n"
    "void main(){\n"
    "    FragColor = color;\n"
    "}\n";


float axes[] = {
    0.0f, 0.0f, 0.0f,  1.0f, 0.0f, 0.0f, 1.0f,
    25.0f, 0.0f, 0.0f,  1.0f, 0.0f, 0.0f, 1.0f,
    0.0f, 0.0f, 0.0f,  0.0f, 1.0f, 0.0f, 1.0f,
    0.0f, 0.0f, 25.0f,  0.0f, 1.0f, 0.0f, 1.0f,
    0.0f, 0.0f, 0.0f,  0.0f, 0.0f, 1.0f, 1.0f,
    0.0, 25.0f, 0.0f,  0.0f, 0.0f, 1.0f, 1.0f,
};

std::vector<float> meshVerticiesVectorX;
std::vector<float> meshVerticiesVectorY;
std::vector<float> meshVerticiesSolid;


void framebuffer_size_callback(GLFWwindow* window, int width, int height){
        if (height != 0){
            glViewport(0, 0, width, height);
            aspect = (float)width/(float)height;
        } 
    }

void processInput(GLFWwindow *window){
    const float cameraSpeed = 0.05f;
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS){
        glfwSetWindowShouldClose(window, true);
    }
    if (glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS){
        POI = glm::vec3(0.0f);
        radius = 2 * xRange[1];
        viewAnglex = 0.5f;
        viewAngley = 0.3;
    }
    if ((((glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT))== GLFW_PRESS) && posx != lastX) && (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) != GLFW_PRESS)){
        mouseDelta = glm::vec2(posx - lastX, posy - lastY);
        viewAnglex -= mouseDelta.x*sensitivity;
        viewAngley += mouseDelta.y*sensitivity;
    }
    else if ((((glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT))== GLFW_PRESS) && posx != lastX) && (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS)){
        mouseDelta = glm::vec2(posx - lastX, posy - lastY);
        viewDir = POI - cameraPos;
        cameraRight = glm::normalize(glm::cross(viewDir, up));
        glm::vec3 cameraUp = glm::normalize(glm::cross(viewDir, cameraRight));
        POI -= glm::vec3(((cameraRight.x * mouseDelta.x) + (cameraUp.x * mouseDelta.y))*0.02f, ((cameraRight.y * mouseDelta.x) + (cameraUp.y * mouseDelta.y))*0.02f, ((cameraRight.z * mouseDelta.x) + (cameraUp.z * mouseDelta.y))*0.01f);
        
        }

}

void scroll_callback(GLFWwindow *window, double xoffset, double yoffset){
    radius -= yoffset * 2;
    radius = std::clamp(radius, 0.5f,1000.0f);
}

void generate_list_vertices(const std::vector<std::vector<float>>& Z, const std::vector<std::vector<std::array<float,2>>>& mc, bool mT){
    if (mT){
        for (int x = 0; x < numPoints; x++){
            for (int y = 0; y < numPoints; y++){
                meshVerticiesVectorY.insert(meshVerticiesVectorY.end(), {mc[x][y][0], mc[x][y][1], Z[x][y], meshColor[0], meshColor[1], meshColor[2], meshColor[3]});
                meshVerticiesVectorX.insert(meshVerticiesVectorX.end(), {mc[y][x][0], mc[y][x][1], Z[x][y], meshColor[0], meshColor[1], meshColor[2], meshColor[3]});
            }
        }
    }
    else if (not mT){
        meshVerticiesSolid.clear();
        for (int x = 0; x < numPoints; x++){
            for (int y = 0; y < numPoints; y++){
                    meshVerticiesSolid.insert(meshVerticiesSolid.end(), {mc[x][y][0], mc[x][y][1], Z[x][y], meshColor[0], meshColor[1], meshColor[2], meshColor[3]});
            }
        }
    }
}

void generate_z_value(std::vector<std::vector<float>>& z, float (*zval)(std::array<float, 2>,float t)){
    float currentTime = glfwGetTime();
    for (int x = 0; x < numPoints; x++){
        for (int y = 0; y < numPoints; y++){
            z[x][y] = zval(meshCoords[x][y],currentTime);
        }
    }
}

void update_z(std::vector<std::vector<float>>& zmat, bool mt){
    if (mt){
        int i = -5;
        for (int x = 0; x < numPoints; x++){
            for (int y = 0; y < numPoints; y++){
                i += 7;
                float newZ = zmat[x][y];
                meshVerticiesVectorX[i] = newZ;
                meshVerticiesVectorY[i] = newZ;
            }
        }
    }
    else if (not mt){
        int i = -5;
        for (int x = 0; x < numPoints; x++){
            for (int y = 0; y < numPoints; y++){
                i += 7;
                float newZ = zmat[x][y];
                meshVerticiesSolid[i] = newZ;
            }
        }
    }
    
}
}

//----------------------Public Functions-------------------------------------

void setMeshColor(float r, float g, float b, float a){
    if (r > 255.0f){
        std::cout << "ERROR: Red value is greater than 255 :: Colors must be within 0-255" << "\n";
        return;
    }
    if (g > 255.0f){
        std::cout << "ERROR: Green value is greater than 255 :: Colors must be within 0-255" << "\n";
        return;
    }
    if (b > 255.0f){
        std::cout << "ERROR: Blue value is greater than 255 :: Colors must be within 0-255" << "\n";
        return;
    }
    if (a > 100.0f){
        std::cout << "ERROR: Alpha value is greater than 100 :: Alpha must be within 0-100" <<"\n";
        return;
    }
    r = r/255;
    g = g/255;
    b = b/255;
    a = a/100;
    meshColor[0] = r;
    meshColor[1] = g;
    meshColor[2] = b;
    meshColor[3] = a;
}

void setBgColor(float r, float g, float b, float a){
    if (r > 255.0f){
        std::cout << "GRAPHGL_ERROR: Red value is greater than 255 :: Colors must be within 0-255" << "\n";
        return;
    }
    if (g > 255.0f){
        std::cout << "GRAPHGL_ERROR: Green value is greater than 255 :: Colors must be within 0-255" << "\n";
        return;
    }
    if (b > 255.0f){
        std::cout << "GRAPHGL_ERROR: Blue value is greater than 255 :: Colors must be within 0-255" << "\n";
        return;
    }
    if (a > 100.0f){
        std::cout << "GRAPHGL_ERROR: Alpha value is greater than 100 :: Alpha must be within 0-100" <<"\n";
        return;
    }
    r = r/255;
    g = g/255;
    b = b/255;
    a = a/100;
    bgColor[0] = r;
    bgColor[1] = g;
    bgColor[2] = b;
    bgColor[3] = a;
}


void visualize(float (*zValues) (std::array<float, 2>, float t), std::array<float, 2> domain, std::array<float, 2> range, float prec, bool meshType, bool anim){
    unsigned int VBO_xComps, VAO_xComps, VBO_yComps, VAO_yComps, VAO_axes, VBO_axes, EBO_solid, VAO_solid, VBO_solid;
    int success;
    char infoLog[512];
    unsigned int vertexShader;
    unsigned int fragmentShader;
    unsigned int shaderProgram;
    unsigned int axeShaderVert;
    unsigned int axeShaderFrag;
    unsigned int axeShaderProgram;

    xRange[0] = domain[0];
    xRange[1] = domain[1];
    yRange[0] = range[0];
    yRange[1] = range[1];
    precision = prec;
    radius = 2 * xRange[1];
    numPoints  = (int)precision;
    mesh.clear();
    meshCoords.clear();
    meshVerticiesVectorX.clear();
    meshVerticiesVectorY.clear();
    zRangeSet = false;
    indices.clear();

    for (int x = 0; x < numPoints - 1; x++){
        for (int y = 0; y < numPoints - 1; y++){
            uint32_t i0 = x * numPoints + y;
            uint32_t i1 = (x + 1) * numPoints + y;
            uint32_t i2 = x * numPoints + (y + 1);
            uint32_t i3 = (x + 1) * numPoints + (y + 1);
            indices.insert(indices.end(), {i0, i1, i2, i1, i3, i2});
        }                
    }
    

//     initialize the function mesh
//     mesh       meshCoords
//     [0, 0, 0]  [{-50, -50} {-49,-50}  {-48,-50}]
//     [0, 0, 0]  [{-50, -49} {-49,-49}  {-48,-49}]
//     [0, 0, 0]  [{-50, -48} {-49,-48}  {-48,-48}]
//     domain = x
//     range = y
    float stepX = (xRange[1] - xRange[0]) / (precision - 1);
    float stepY = (yRange[1] - yRange[0]) / (precision - 1);
    for (int xi = 0; xi < numPoints; xi++){
        float i = xRange[0] + xi * stepX;
        std::vector<float> meshRan;
        std::vector<std::array<float, 2>> ranCoords;
        for (int yi = 0; yi < numPoints; yi++){
            float id = yRange[0] + yi * stepY;
            meshRan.push_back(0.0f);
            ranCoords.push_back({i, id});
        }
    mesh.push_back(meshRan);
    meshCoords.push_back(ranCoords);
    }
    generate_z_value(mesh, zValues);
    generate_list_vertices(mesh, meshCoords, meshType);

    

//  window
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    GLFWwindow* window = glfwCreateWindow(800,600, "Graphing",NULL,NULL);
    if (window == NULL){
        std::cout << "GRAPHGL_ERROR: Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return;
    }
    glfwMakeContextCurrent(window);
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)){
        std::cout << "GRAPHGL_ERROR: Failed to initialize GLAD" << std::endl;
        glfwTerminate();
        return;
    }
    glViewport(0, 0, 800, 600);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetInputMode(window, GLFW_STICKY_MOUSE_BUTTONS, GLFW_TRUE);
    glfwSetScrollCallback(window, scroll_callback);


    

    glGenBuffers(1, &VBO_xComps);
    glGenVertexArrays(1, &VAO_xComps);

    glGenBuffers(1, &VBO_yComps);
    glGenVertexArrays(1, &VAO_yComps);

    glGenBuffers(1, &VBO_axes);
    glGenVertexArrays(1, &VAO_axes);

    glGenBuffers(1, &EBO_solid);
    glGenBuffers(1, &VBO_solid);
    glGenVertexArrays(1, &VAO_solid);
    

//  shaders
    vertexShader = glCreateShader(GL_VERTEX_SHADER);
    fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    axeShaderVert = glCreateShader(GL_VERTEX_SHADER);
    axeShaderFrag = glCreateShader(GL_FRAGMENT_SHADER);
    shaderProgram = glCreateProgram();
    axeShaderProgram = glCreateProgram();

    glShaderSource(axeShaderVert, 1, &vertexShaderSourceWire, NULL);
    glShaderSource(axeShaderFrag, 1, &fragmentShaderSourceWire, NULL);

    if (!meshType){
        glShaderSource(vertexShader, 1, &vertexShaderSource, NULL);
        glShaderSource(fragmentShader, 1, &fragmentShaderSource, NULL);
    }
    else if (meshType){
        glShaderSource(vertexShader, 1, &vertexShaderSourceWire, NULL);
        glShaderSource(fragmentShader, 1, &fragmentShaderSourceWire, NULL);
    }
    

    glCompileShader(vertexShader);
    glGetShaderiv(vertexShader, GL_COMPILE_STATUS, &success);
    if (!success){
        glGetShaderInfoLog(vertexShader, 512, NULL, infoLog);
        std::cout << "GRAPHGL_ERROR::SHADER::VERTEX::COMPILATION_FAILED\n" << infoLog << std::endl;
    }

    glCompileShader(fragmentShader);
    glGetShaderiv(fragmentShader, GL_COMPILE_STATUS, &success);
    if (!success){
        glGetShaderInfoLog(fragmentShader, 512, NULL, infoLog);
        std::cout << "GRAPHGL_ERROR::SHADER::FRAGMENT::COMPILATION_FAILED\n" << infoLog << std::endl;
    }


    glCompileShader(axeShaderVert);
    glGetShaderiv(axeShaderVert, GL_COMPILE_STATUS, &success);
    if (!success){
        glGetShaderInfoLog(axeShaderVert, 512, NULL, infoLog);
        std::cout << "GRAPHGL_ERROR::AXE_SHADER::VERTEX::COMPILATION_FAILED\n" << infoLog << std::endl;
    }
    glCompileShader(axeShaderFrag);
    glGetShaderiv(axeShaderFrag, GL_COMPILE_STATUS, &success);
    if (!success){
        glGetShaderInfoLog(axeShaderFrag, 512, NULL, infoLog);
        std::cout << "GRAPHGL_ERROR::AXE_SHADER::FRAGMENT::COMPILATION_FAILED\n" << infoLog << std::endl;
    }


    glAttachShader(shaderProgram, vertexShader);
    glAttachShader(shaderProgram, fragmentShader);
    glLinkProgram(shaderProgram);
    glGetProgramiv(shaderProgram, GL_LINK_STATUS, &success);
    if (!success) {
        glGetProgramInfoLog(shaderProgram, 512, NULL, infoLog);
        std::cout << "GRAPHGL_ERROR::SHADER::LINKING_FAILED\n" << infoLog << std::endl;

    }

    glAttachShader(axeShaderProgram, axeShaderVert);
    glAttachShader(axeShaderProgram, axeShaderFrag);
    glLinkProgram(axeShaderProgram);
    glGetProgramiv(axeShaderProgram, GL_LINK_STATUS, &success);
    if (!success) {
        glGetProgramInfoLog(axeShaderProgram, 512, NULL, infoLog);
        std::cout << "GRAPHGL_ERROR::AXE_SHADER::LINKING_FAILED\n" << infoLog << std::endl;

    }

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);
    glDeleteShader(axeShaderVert);
    glDeleteShader(axeShaderFrag);

//  Buffers
    if (meshType){
        glBindVertexArray(VAO_xComps);
        glBindBuffer(GL_ARRAY_BUFFER, VBO_xComps);
        glBufferData(GL_ARRAY_BUFFER, meshVerticiesVectorX.size() * sizeof(float), meshVerticiesVectorX.data(), GL_DYNAMIC_DRAW);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 7 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(0);

        glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, 7 * sizeof(float), (void*)(3*sizeof(float)));
        glEnableVertexAttribArray(1);


        glBindVertexArray(VAO_yComps);
        glBindBuffer(GL_ARRAY_BUFFER, VBO_yComps);
        glBufferData(GL_ARRAY_BUFFER, meshVerticiesVectorY.size() * sizeof(float), meshVerticiesVectorY.data(), GL_DYNAMIC_DRAW);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 7 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(0);

        glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, 7 * sizeof(float), (void*)(3*sizeof(float)));
        glEnableVertexAttribArray(1);
    }
    else if (!meshType){
        glBindVertexArray(VAO_solid);
        glBindBuffer(GL_ARRAY_BUFFER, VBO_solid);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO_solid);

        glBufferData(GL_ARRAY_BUFFER, meshVerticiesSolid.size() * sizeof(float), meshVerticiesSolid.data(), GL_DYNAMIC_DRAW);

        glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(uint32_t), indices.data(), GL_STATIC_DRAW);

        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 7 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(0);

        glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, 7 * sizeof(float), (void*)(3*sizeof(float)));
        glEnableVertexAttribArray(1);

    }
    else {
        std::cout << "GRAPHGL_ERROR: Mesh type \"" << meshType << "\" is unsupported"; 
    }   
    glBindVertexArray(VAO_axes);
    glBindBuffer(GL_ARRAY_BUFFER, VBO_axes);
    glBufferData(GL_ARRAY_BUFFER, sizeof(axes), axes, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 7 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, 7 * sizeof(float), (void*)(3*sizeof(float)));
    glEnableVertexAttribArray(1);


    int modelLoc = glGetUniformLocation(shaderProgram, "model");
    int viewLoc = glGetUniformLocation(shaderProgram, "view");
    int projLoc = glGetUniformLocation(shaderProgram, "projection");

    int axModelLoc = glGetUniformLocation(axeShaderProgram, "model");
    int axViewLoc  = glGetUniformLocation(axeShaderProgram, "view");
    int axProjLoc  = glGetUniformLocation(axeShaderProgram, "projection");

    glm::mat4 view = glm::mat4(1.0f), projection = glm::mat4(1.0f), model = glm::mat4(1.0f);
    model = glm::translate(model, glm::vec3(0.0f, 0.0f, 0.0f));
    model = glm::rotate(model, glm::radians(90.0f),glm::vec3(-1.0f, 0.0f, 0.0f));
    projection = glm::perspective(glm::radians(45.0f), aspect, 0.1f, 500.0f);

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);


//  RUNNING LOOP
    while(!glfwWindowShouldClose(window)){
        glfwGetCursorPos(window, &posx, &posy);

        processInput(window);

        if (anim) {
            if (meshType){

                generate_z_value(mesh, zValues);
                update_z(mesh, meshType);

                //send update to gpu
                glBindBuffer(GL_ARRAY_BUFFER, VBO_xComps);
                glBufferSubData(GL_ARRAY_BUFFER, 0, meshVerticiesVectorX.size() * sizeof(float), meshVerticiesVectorX.data());

                glBindBuffer(GL_ARRAY_BUFFER, VBO_yComps);
                glBufferSubData(GL_ARRAY_BUFFER, 0, meshVerticiesVectorY.size() * sizeof(float), meshVerticiesVectorY.data());
            }
            else if (!meshType){
                generate_z_value(mesh, zValues);
                update_z(mesh, meshType);
                glBindBuffer(GL_ARRAY_BUFFER, VBO_solid);
                glBufferSubData(GL_ARRAY_BUFFER, 0, meshVerticiesSolid.size() * sizeof(float), meshVerticiesSolid.data());
                
            }
            
        }

        //Background
        glClearColor(bgColor[0], bgColor[1], bgColor[2], bgColor[3]);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        viewAngley = std::clamp(viewAngley, -1.57f, 1.57f);
        
        glm::vec3 offset;
        offset.x = sin(viewAnglex) * cos(viewAngley) * radius;
        offset.z = cos(viewAnglex) * cos(viewAngley)* radius;
        offset.y = sin(viewAngley) * radius;
        cameraPos = POI + offset;
        view = glm::lookAt(cameraPos, POI, up);

        projection = glm::perspective(glm::radians(45.0f), aspect, 0.1f, 500.0f);

        glUseProgram(shaderProgram);
        glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(model));
        glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(projLoc, 1, GL_FALSE, glm::value_ptr(projection));

        glUseProgram(axeShaderProgram);
        glUniformMatrix4fv(axModelLoc, 1, GL_FALSE, glm::value_ptr(model));
        glUniformMatrix4fv(axViewLoc, 1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(axProjLoc, 1, GL_FALSE, glm::value_ptr(projection));

        glBindVertexArray(VAO_axes);
        glDrawArrays(GL_LINES, 0, 6);

        glUseProgram(shaderProgram);

        //mesh
        if (meshType){
            glBindVertexArray(VAO_xComps);
            for (int i = 0; i < numPoints; i++){
                glDrawArrays(GL_LINE_STRIP, i * numPoints, numPoints);
            }
            glBindVertexArray(VAO_yComps);
            for (int i = 0; i < numPoints; i++){
                glDrawArrays(GL_LINE_STRIP, i * numPoints, numPoints);
            }
        }
        if (! meshType){
            glBindVertexArray(VAO_solid);
            glDrawElements(GL_TRIANGLES, (GLsizei)indices.size(), GL_UNSIGNED_INT, 0);
        }
        
        glBindVertexArray(0);

        glfwGetCursorPos(window, &lastX, &lastY);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }
    glfwTerminate();

}
