#include "resources.h"
#include <iostream>

#define STB_IMAGE_IMPLEMENTATION
#include "SDL3_image/SDL_image.h"
#include "engine/Mesh/ModelLoader.h"

SDL_Texture* Resources::loadTexture(SDL_Renderer* renderer, const std::string& filePath)
{
	SDL_Texture* tex = IMG_LoadTexture(renderer, filePath.c_str());
	SDL_SetTextureScaleMode(tex, SDL_ScaleMode::SDL_SCALEMODE_NEAREST);

	return tex;
	
}

MIX_Audio* Resources::loadAudio(MIX_Mixer* mixer, const std::string& filePath)
{
	MIX_Audio* audio = MIX_LoadAudio(mixer, filePath.c_str(), true);
	audioList.push_back(audio);

	return audio;
}

void Resources::load(SDLState& state)
{
	//load mesh
	chairMesh = MeshLoader::LoadModel("data/Mesh/Chair/Chair.fbx"); 
	state.renderer.LoadMeshToGPU(chairMesh);

	rifle = MeshLoader::LoadModel("data/Mesh/Rifle/Rifle.obj");
	rifle.importRotationOffset = glm::vec3(90.0f, -180.0f, 90.0f);
	state.renderer.LoadMeshToGPU(rifle);

	enemy = MeshLoader::LoadModel("data/Mesh/Enemy/Devil.obj");
	enemy.importRotationOffset = glm::vec3(90.0f, 180.0f, 0.0f);
	state.renderer.LoadMeshToGPU(enemy);

	boxMesh = BoxMesh::Create(glm::vec3(1.0f, 1.0f, 1.0f));
	state.renderer.LoadMeshToGPU(boxMesh);

	sphereMesh = SphereMesh::Create(0.5f, 32, 32);
	state.renderer.LoadMeshToGPU(sphereMesh);

	//load mesh texture
	chairTexture = state.renderer.LoadTexture("data/Mesh/Chair/DefaultMaterial_albedo.jpg");
	rifleTexture = state.renderer.LoadTexture("data/Mesh/Rifle/T_gun_BC.png");
	whiteTexture = state.renderer.LoadTexture("data/Mesh/WhiteTexture.png");
	greyTexture = state.renderer.LoadTexture("data/Mesh/GreyTexture.png");
	redTexture = state.renderer.LoadTexture("data/Mesh/RedTexture.png");
	enemyTexture = state.renderer.LoadTexture("data/Mesh/Enemy/Body_color_1.png");


	//load audio
	audioShoot = loadAudio(state.mixer, "data/audio/shoot.wav");
	audioShootHit = loadAudio(state.mixer, "data/audio/wall_hit.wav");
	audioEnemyHit = loadAudio(state.mixer, "data/audio/enemy_hit.wav");

	musicMain = loadAudio(state.mixer, "data/audio/Juhani Junkala [Retro Game Music Pack] Level 1.mp3");
}

void Resources::unload()
{
	for (SDL_Texture* tex : textures)
	{
		SDL_DestroyTexture(tex);
	}

	for (auto& audio : audioList)
	{
		MIX_DestroyAudio(audio);
	}
}