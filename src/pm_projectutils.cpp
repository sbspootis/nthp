
#include "pm_editor.hpp"
using namespace nthp::pm::editor;



int Scene::importNewTexture(std::string filename, std::string nameInternal) {
        textureList.push_back(textureObject());
        if(textureList.back().texture.autoLoadTextureFile(filename.c_str(), &nthp::script::activePalette, nthp::core.getRenderer())) {
                textureList.pop_back();
                return 1;
        }

        textureList.back().identifier.constName = nameInternal;
        textureList.back().identifier.value = std::to_string(textureList.size() - 1);
        textureList.back().singleTextureFrame.texture = textureList.back().texture.getTextureData().texture;
        textureList.back().singleTextureFrame.src = { 0, 0, (int)textureList.back().texture.getTextureData().getMetaData().x, (int)textureList.back().texture.getTextureData().getMetaData().y };
        textureList.back().filePath = filename;

        return 0;
}

void Scene::deleteTexture(unsigned int target) {
        textureList[target].texture.clean();
        textureList.erase(textureList.begin()+target);

        for(size_t i = 0; i < textureList.size(); ++i) {
                textureList[i].identifier.value = std::to_string(i);
        }

}

void Scene::regenAllTextures() {
        for(size_t i = 0; i < textureList.size(); ++i) {
                textureList[i].texture.getTextureData().regenerateTexture(&nthp::script::activePalette, nthp::core.getRenderer());
        }
}


void Scene::addNewFrameset() {
        frameSetList.push_back(frameSetObject());
        frameSetList.back().frameSet.clear();

        frameSetList.back().identifier.constName = std::string("newFrameset") + std::to_string(frameSetList.size() - 1);
        frameSetList.back().identifier.value = std::to_string(frameSetList.size() - 1);

        frameSetList.back().textureID = -1;
        frameSetList.back().frameSet.push_back({0, 0, 0, 0});
}

void Scene::deleteFrameset(unsigned int index) {
        if(index >= frameSetList.size()) { return; }

        frameSetList.erase(frameSetList.begin()+index);
        for(size_t i = 0; i < frameSetList.size(); ++i) {
                frameSetList[i].identifier.value = std::to_string(i);
        }
}


unsigned int Scene::createSchematic(std::string name) {
        schematicList.push_back(objectTypeSchematic());

        schematicList.back().name = name;
        schematicList.back().renderSize = nthp::vectf64(0,0);
        schematicList.back().hitboxSize = nthp::vectf64(0,0);
        schematicList.back().hitboxOffset = nthp::vectf64(0,0);
        schematicList.back().framesetIndex = -1;
        schematicList.back().groupName = name + "_group";

        return schematicList.size() - 1;
}


void Scene::constructSchematicFrameset(unsigned int schematicID) {
        auto& schematic = schematicList[schematicID];
        if(schematic.framesetIndex < 0 || schematic.framesetIndex >= frameSetList.size()) { return; }

        auto& frameset = frameSetList[schematic.framesetIndex];
        if(frameset.textureID < 0) { return; }

        schematic.constructedFrameset.clear();

        for(size_t i = 0; i < frameset.frameSet.size(); ++i) {
                schematic.constructedFrameset.push_back(nthp::texture::Frame(textureList[frameset.textureID].texture.getTextureData().getTexture(), frameset.frameSet[i]));
        }

}

void Scene::constructAllSchematicFramesets() {
        for(size_t i = 0; i < schematicList.size(); ++i) {
                constructSchematicFrameset(i);
        }
}


void Scene::deleteSchematic(unsigned int ID) {
        if(ID >= schematicList.size()) { return; }

        schematicList.erase(schematicList.begin()+ID);

        // Schematics have no nessesary order for script purposes.
}




void Scene::addEntity(unsigned int schematicID, nthp::worldPosition position) {
        entityList.push_back(entityObject());
        entityList.back().entity.init();

        auto& schema = schematicList[schematicID];
        
        entityList.back().targetSchema = schematicID;
        entityList.back().identifier.constName = std::string("new") + schema.name + std::to_string(entityList.size() - 1);
        entityList.back().identifier.value = std::to_string(entityList.size() - 1);
        entityList.back().groupName = schema.groupName;
        
        entityList.back().layer = 0;

        if(schema.framesetIndex >= 0 && schema.framesetIndex < frameSetList.size())
                entityList.back().entity.importFrameData(schema.constructedFrameset.data(), schema.constructedFrameset.size(), false);
        else
                entityList.back().entity.importFrameData(nullptr, 0, false);

        entityList.back().entity.setRenderSize(nthp::vectFixed(nthp::doubleToFixed(schema.renderSize.x), nthp::doubleToFixed(schema.renderSize.y)));
        entityList.back().entity.setHtiboxSize(nthp::vectFixed(nthp::doubleToFixed(schema.hitboxSize.x), nthp::doubleToFixed(schema.hitboxSize.y)));
        entityList.back().entity.setHitboxOffset(nthp::vectFixed(nthp::doubleToFixed(schema.hitboxOffset.x), nthp::doubleToFixed(schema.hitboxOffset.y)));
        entityList.back().entity.setCurrentFrame(0);
        entityList.back().entity.setPosition(position);
}

void Scene::deleteEntity(unsigned int ID) {
        if(ID < entityList.size()) {
                entityList.erase(entityList.begin()+ID);

                for(size_t i = 0; i < entityList.size(); ++i) {
                        entityList[i].identifier.value = std::to_string(i);
                }
        }
}


void Scene::updateEntitySchematicData(unsigned int entityID) {
        entityObject& entityTarget = entityList[entityID];
        objectTypeSchematic& schema = schematicList[entityTarget.targetSchema];
        
        if(schema.framesetIndex >= 0 && schema.framesetIndex < frameSetList.size()) {
                if(frameSetList[schema.framesetIndex].textureID < 0 || (frameSetList[schema.framesetIndex].textureID >= textureList.size()))
                        entityTarget.entity.importFrameData(NULL, 0, false);
                else
                        entityTarget.entity.importFrameData(schema.constructedFrameset.data(), schema.constructedFrameset.size(), false);
        }
        else {
                entityTarget.entity.importFrameData(NULL, 0, false);
        }


        entityTarget.entity.setRenderSize(nthp::vectFixed(nthp::doubleToFixed(schema.renderSize.x), nthp::doubleToFixed(schema.renderSize.y)));
        entityTarget.entity.setHtiboxSize(nthp::vectFixed(nthp::doubleToFixed(schema.hitboxSize.x), nthp::doubleToFixed(schema.hitboxSize.y)));
        entityTarget.entity.setHitboxOffset(nthp::vectFixed(nthp::doubleToFixed(schema.hitboxOffset.x), nthp::doubleToFixed(schema.hitboxOffset.y)));
        entityTarget.entity.setCurrentFrame(0);
}

void Scene::updateAllEntitySchematicData() {
        
        for(size_t i = 0; i < entityList.size(); ++i) {
                updateEntitySchematicData(i);
        }
}











int Project::newEmptyProject(const char* name, const char* src) {
        projectName = name;
        sourceDirectory = src;
        sceneList.clear();

        sceneList.push_back(Scene("scene0"));
        currentScene = 0;
        allowModification = true;
        
        return 0;
}

int Project::addNewScene() {
        std::string name = "scene" + std::to_string(sceneList.size());

        sceneList.push_back(Scene(name.c_str()));
        currentScene = sceneList.size() - 1;

        return 0;
}




// Not gonna overcomplicate with binary or super structured output. Everything here is developer side
// anyway, so plain text is nice in case you want to edit something without having to open the entire project.
void Project::writeProjectFile(const char* filename) {
        std::fstream file(filename, std::ios::out);

        if(file.fail()) {
                PRINT_DEBUG_ERROR("Failed to save project file.\n");
                return;
        }

        // Project pararmeters / defaults.

        file << projectName << std::endl;
        file << sourceDirectory << std::endl;
        file << defaultVirtualRes.x << " " << defaultVirtualRes.y << std::endl;

        for(size_t sceneIter = 0; sceneIter < sceneList.size(); ++sceneIter) {
                auto& scene = sceneList[sceneIter];
                file << "SCENE " << scene.name << std::endl;
                file << scene.xVirtualRes << " " << scene.yVirtualRes << std::endl;
                file << scene.paletteFile << std::endl;

                // Write Texture List.
                for(size_t textureIter = 0; textureIter < scene.textureList.size(); ++textureIter) {
                        file << "TEXTURE " << scene.textureList[textureIter].identifier.constName <<  " " << scene.textureList[textureIter].filePath << std::endl;
                }

                // Write frameset list.
                for(size_t framesetIter = 0; framesetIter < scene.frameSetList.size(); ++framesetIter) {
                        file << "FRAMESET " << scene.frameSetList[framesetIter].identifier.constName << " " << scene.textureList[scene.frameSetList[framesetIter].textureID].identifier.constName << std::endl;
                        for(int i = 0; i < scene.frameSetList[framesetIter].frameSet.size(); ++i) {
                                file << scene.frameSetList[framesetIter].frameSet[i].x << " " << scene.frameSetList[framesetIter].frameSet[i].y << " " << scene.frameSetList[framesetIter].frameSet[i].w << " " << scene.frameSetList[framesetIter].frameSet[i].h << std::endl;
                        }
                        file << "END" << std::endl;
                }

                for(size_t schemaIter = 0; schemaIter < scene.schematicList.size(); ++schemaIter) {
                        file << "ENT_SCHEMA " << scene.schematicList[schemaIter].name <<  " " << scene.frameSetList[scene.schematicList[schemaIter].framesetIndex].identifier.constName << " " << scene.schematicList[schemaIter].groupName
                        << " " << scene.schematicList[schemaIter].renderSize.x << " " << scene.schematicList[schemaIter].renderSize.y
                        << " " << scene.schematicList[schemaIter].hitboxSize.x << " " << scene.schematicList[schemaIter].hitboxSize.y
                        << " " << scene.schematicList[schemaIter].hitboxOffset.x << " " << scene.schematicList[schemaIter].hitboxOffset.y
                        << std::endl;
                }

                for(size_t entIter = 0; entIter < scene.entityList.size(); ++entIter) {
                        file << "ENT " << scene.entityList[entIter].identifier.constName << " " << scene.schematicList[scene.entityList[entIter].targetSchema].name << " " << scene.entityList[entIter].groupName << " " << nthp::fixedToDouble(scene.entityList[entIter].entity.getPosition().x) << " " << nthp::fixedToDouble(scene.entityList[entIter].entity.getPosition().y) << " " << scene.entityList[entIter].layer << std::endl;
                }

                file << "SCENE_END" << std::endl;
        }

}




int Project::importProjectFile(const char* filename) {

        std::fstream file(filename, std::ios::in);
        std::string fileRead;   // classic.

        std::string nameRead;

        if(file.fail()) {
                PRINT_DEBUG_ERROR("Unable to open project file [%s]; File inaccessible.\n", filename);
                return 1;
        }

        // Import Project parameters.

        file >> projectName;
        file >> sourceDirectory;
        file >> defaultVirtualRes.x;
        file >> defaultVirtualRes.y;


        bool activeScene = false;

        // Frankly shocking.
        bool killTheLoop = false;
        while(!killTheLoop) {

                do {
                        file >> fileRead;
                        
                        if(fileRead == "SCENE") {
                                file >> fileRead;
                                addNewScene();
                                sceneList.back().name = fileRead;

                                activeScene = true;
                                file >> sceneList.back().xVirtualRes;
                                file >> sceneList.back().yVirtualRes;
                                file >> sceneList.back().paletteFile;
                                nthp::script::activePalette.importPaletteFromFile(sceneList.back().paletteFile.c_str());
                                
                                break;
                        }

                        if(activeScene) {
                                if(fileRead == "TEXTURE") {
                                        file >> nameRead;
                                        file >> fileRead;

                                        if(sceneList.back().importNewTexture(fileRead, nameRead)) { return 1; }
                                        else { PRINT_DEBUG("Imported texture [%s].\n", nameRead.c_str()); }

                                        break;
                                }

                                if(fileRead == "FRAMESET") {
                                        file >> nameRead;
                                        file >> fileRead;
                                        bool matchedTexture = false;
                                        sceneList.back().addNewFrameset();
                                        sceneList.back().frameSetList.back().identifier.constName = nameRead;

                                        
                                        for(size_t i = 0; i < sceneList.back().textureList.size(); ++i) {
                                                if(fileRead == sceneList.back().textureList[i].identifier.constName) {
                                                        
                                                        sceneList.back().frameSetList.back().searchTextureName = fileRead;
                                                        sceneList.back().frameSetList.back().textureID = i;
                                                        matchedTexture = true;
                                                        break;
                                                }
                                        }

                                        if(!matchedTexture) {
                                                sceneList.back().frameSetList.back().textureID = -1;
                                        }

                                        file >> fileRead;
                                        
                                        while(fileRead != "END") {
                                                try {
                                                        
                                                        sceneList.back().frameSetList.back().frameSet.back().x = std::stoi(fileRead);
                                                        file >> fileRead;
                                                        sceneList.back().frameSetList.back().frameSet.back().y = std::stoi(fileRead);
                                                        file >> fileRead;
                                                        sceneList.back().frameSetList.back().frameSet.back().w = std::stoi(fileRead);
                                                        file >> fileRead;
                                                        sceneList.back().frameSetList.back().frameSet.back().h = std::stoi(fileRead);
                                                        file >> fileRead;
                                                        sceneList.back().frameSetList.back().frameSet.push_back({0,0,0,0}); // Push back at the end because addNewFrameset() adds an empty frame.
                                                }
                                                catch(std::invalid_argument) {
                                                        PRINT_DEBUG_ERROR("Unable to import frameset; Invalid non-positional frame data.\n");
                                                        return 1;
                                                }
                                        }
                                        break;
                                }

                                if(fileRead == "ENT_SCHEMA") {
                                        file >> nameRead;
                                        file >> fileRead;


                                        sceneList.back().createSchematic(nameRead);
                                        bool validFramesetAssigned = false;
                                        for(size_t i = 0; i < sceneList.back().frameSetList.size(); ++i) {
                                                if(fileRead == sceneList.back().frameSetList[i].identifier.constName) {
                                                        sceneList.back().schematicList.back().searchFramesetName = fileRead;
                                                        sceneList.back().schematicList.back().framesetIndex = i;
                                                        validFramesetAssigned = true;

                                                        break;
                                                }
                                        }
                                        if(!validFramesetAssigned) {
                                                sceneList.back().schematicList.back().framesetIndex = -1;
                                        }
                                        file >> sceneList.back().schematicList.back().groupName;
                                        file >> sceneList.back().schematicList.back().renderSize.x;
                                        file >> sceneList.back().schematicList.back().renderSize.y;
                                        file >> sceneList.back().schematicList.back().hitboxSize.x;
                                        file >> sceneList.back().schematicList.back().hitboxSize.y;
                                        file >> sceneList.back().schematicList.back().hitboxOffset.x;
                                        file >> sceneList.back().schematicList.back().hitboxOffset.y;


                                        break;
                                }

                                if(fileRead == "ENT") {
                                        file >> nameRead;
                                        file >> fileRead;
                                        bool matchedSchema = false;
                                        for(size_t i = 0; i < sceneList.back().schematicList.size(); ++i) {
                                                if(fileRead == sceneList.back().schematicList[i].name) {
                                                        sceneList.back().addEntity(i, nthp::worldPosition(0,0));
                                                        sceneList.back().entityList.back().identifier.constName = nameRead;
                                                        sceneList.back().entityList.back().targetSchema = i;
                                                        file >> sceneList.back().entityList.back().groupName;
                                                        

                                                        file >> fileRead;       // reuse variables yes
                                                        file >> nameRead;
                                                        try {
                                                                sceneList.back().entityList.back().entity.setPosition(nthp::worldPosition(nthp::doubleToFixed(std::stof(fileRead)), nthp::doubleToFixed(std::stof(nameRead))));
                                                                
                                                                file >> fileRead;
                                                                sceneList.back().entityList.back().layer = std::stoi(fileRead);
                                                        
                                                        }
                                                        catch(std::invalid_argument) {
                                                                PRINT_DEBUG_WARNING("Invalid positional data entered in entity configuration. Setting default position (0,0).\n");
                                                                sceneList.back().entityList.back().entity.setPosition(nthp::worldPosition(0,0));
                                                        }

                                                        

                                                        matchedSchema = true;
                                                        break;
                                                }
                                        }

                                        if(!matchedSchema) {
                                                PRINT_DEBUG_ERROR("Unable to configure entity; [%s] not a valid schematic.\n", fileRead.c_str());
                                                return 1;
                                        }


                                        break;
                                }

                                if(fileRead == "SCENE_END") {
                                        // Once all the raws are imported, construct the compiled stuff.
                                        sceneList.back().regenAllTextures();
                                        sceneList.back().constructAllSchematicFramesets();
                                        sceneList.back().updateAllEntitySchematicData();

                                        activeScene = false;


                                        break;
                                }




                        } // if (activeScene)

                        if(file.eof() || fileRead == "PROJECT_END") { killTheLoop = true; break; }


                        // Default
                        PRINT_DEBUG_ERROR("Unable to load project file [%s]; Unexpected symbol [%s].\n", filename, fileRead.c_str());
                        return 1;

                } while(false);


        } // while(!killTheLoop)


        allowModification = true;
        currentScene = 0;
        nthp::script::activePalette.importPaletteFromFile(sceneList[0].paletteFile.c_str());

        PRINT_DEBUG("Successfully imported project file [%s].\n", filename);

        file.close();
        return 0;
}