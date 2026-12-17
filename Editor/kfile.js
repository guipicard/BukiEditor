const path = require("path");
const fs = require("fs");

// Resolve paths relative to this kfile.js directory and canonicalize casing
function norm(p) {
    let resolved = path.resolve(__dirname, p);
    if (process.platform === "win32") {
        // Enforce uppercase drive letter
        if (resolved.length >= 2 && resolved[1] === ":") {
            resolved = resolved[0].toUpperCase() + resolved.slice(1);
        }
        // Match exact Windows folder casing on disk if the path exists (ignoring globs)
        if (!resolved.includes("*") && fs.existsSync(resolved)) {
            resolved = fs.realpathSync.native(resolved);
        }
    }
    return resolved;
}

// Helper for include directories located in the parent (Solution root) folder
const rootInc = (p) => norm(path.join("..", p));

let project = new Project("Editor");

project.setCStd("c17");
project.setCppStd("c++20");

project.kore = false;
project.isStaticLib = false;
project.isLibrary = false;

// Root-level include directories (normalized via parent folder)
project.addIncludeDir(rootInc("Editor/includes"));
project.addIncludeDir(rootInc("vendor/imgui-docking"));
project.addIncludeDir(rootInc("vendor/imgui-docking/backends"));
project.addIncludeDir(rootInc("vendor/SDL3-3.4.4/include"));
project.addIncludeDir(rootInc("vendor/glm"));
project.addIncludeDir(rootInc("vendor/json-develop/single_include"));

project.addIncludeDir(rootInc("UserProject/includes"));

project.addIncludeDir(rootInc("Engine/includes"));
project.addIncludeDir(rootInc("Engine/includes/Components"));
project.addIncludeDir(rootInc("Engine/includes/Components/Animation"));
project.addIncludeDir(rootInc("Engine/includes/Core"));
project.addIncludeDir(rootInc("Engine/includes/Graphics"));
project.addIncludeDir(rootInc("Engine/includes/MetaData"));
project.addIncludeDir(rootInc("Engine/includes/Platform"));
project.addIncludeDir(rootInc("Engine/includes/Types"));
project.addIncludeDir(rootInc("Engine/includes/Utils"));

project.addIncludeDir(rootInc("vendor/glad/include"));

// Files relative to this kfile.js
project.addFile(norm("../vendor/glad/src/glad.c"));
project.addFile(norm("src/*.cpp"));
project.addFile(norm("includes/*.h"));

project.setDebugDir(norm("../Deployment"));

resolve(project);

// OLD WAY WITH UNNORMALIZED PATHS

// const path = require("path");
// let project = new Project("Editor");

// project.setCStd("c17");
// project.setCppStd("c++20");

// project.kore = false;
// project.isStaticLib = false;
// project.isLibrary = false;

// project.addIncludeDir("./Editor/includes");
// project.addIncludeDir("./vendor/imgui-docking");
// project.addIncludeDir("./vendor/imgui-docking/backends");
// project.addIncludeDir("./vendor/SDL3-3.4.4/include");
// project.addIncludeDir("./vendor/glm");
// project.addIncludeDir("./vendor/json-develop/single_include");

// project.addIncludeDir("./UserProject/includes");

// project.addIncludeDir("./Engine/includes");
// project.addIncludeDir("./Engine/includes/Components");
// project.addIncludeDir("./Engine/includes/Components/Animation");
// project.addIncludeDir("./Engine/includes/Core");
// project.addIncludeDir("./Engine/includes/Graphics");
// project.addIncludeDir("./Engine/includes/MetaData");
// project.addIncludeDir("./Engine/includes/Platform");
// project.addIncludeDir("./Engine/includes/Types");
// project.addIncludeDir("./Engine/includes/Utils");

// project.addIncludeDir("./vendor/glad/include");
// project.addFile("../vendor/glad/src/glad.c");

// project.addFile("src/*.cpp");
// project.addFile("includes/*.h");

// project.setDebugDir("../Deployment");

// resolve(project);