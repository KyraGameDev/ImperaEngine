#ifndef IMPERAENGINE_MAP_MAPRENDERER_HPP
#define IMPERAENGINE_MAP_MAPRENDERER_HPP

#include "Map.hpp"
#include "MapChunkManager.hpp"
#include "Camera.hpp"

#include <SDL3/SDL.h>
#include <cmath>
#include <iostream>


namespace impera {
		
	template<class T>	
	class MapRenderer {
	
		T* m_Map = nullptr;
		
		MapChunkManager m_MapChunkManager;
		
		public:
						
		bool init(T* map) {
			if(!map) {
				return false;
			}
			m_Map = map;
			if(!m_MapChunkManager.init(map)) {
				return false;
			}
			for(int y = 0; y < map->getHeight(); ++y) {
				for( int x = 0; x < map->getWidth(); ++x) {
					int chunkX = x / CHUNK_SIZE;
					int chunkY = y / CHUNK_SIZE;
					int chunkId = m_MapChunkManager.getChunkId(chunkX,chunkY);
					if(m_MapChunkManager.isValid(chunkId)) {
						Province* province = map->getProvince({float(x),float(y)});
						if(province) {
							province->chunks.insert(chunkId);
						}
					}
				}
			}
			return true;
		}

		
		void setRegionDirty( Province* province ) {
			if(!province) {
				return;
			}
			for(auto& chunk : province->chunks) {
				impera::MapChunk* ch = m_MapChunkManager.getChunk( chunk );
				if(ch) {
					ch->dirty = true;
				}
			}
		}
	
		void draw(SDL_Renderer* renderer, const Camera& camera, MapModeRenderer<T>* mapModeRenderer) {
			if(!m_Map | !renderer | !mapModeRenderer) {
				return;
			}
			const SDL_FRect visible = camera.visibleWorldRect();
			const int minCX = std::max(0, (int)std::floor(visible.x / CHUNK_SIZE));
			const int minCY = std::max(0, (int)std::floor(visible.y / CHUNK_SIZE));
			const int maxCX = std::min(m_MapChunkManager.getChunksX() - 1, (int)(std::floor(visible.x + visible.w) / CHUNK_SIZE));
			const int maxCY = std::min(m_MapChunkManager.getChunksY() - 1, (int)(std::floor(visible.y + visible.h) / CHUNK_SIZE));
				
			for(int cy = minCY; cy <= maxCY; ++cy) {
				for(int cx = minCX; cx <= maxCX; ++cx) {
					MapChunk* chunk = m_MapChunkManager.getChunk(cx, cy);
					if(!chunk) {
						continue;
					}
					if(chunk->dirty) {
						m_MapChunkManager.rebuildChunk<T>(m_Map, chunk, mapModeRenderer);
						m_MapChunkManager.uploadChunk(renderer, chunk);
					}
					SDL_FRect destination {
						float(cx * CHUNK_SIZE),
						float(cy * CHUNK_SIZE),
						float(CHUNK_SIZE),
						float(CHUNK_SIZE)
					};
						
					SDL_FPoint topLeft = camera.worldToScreen(destination.x, destination.y);
					destination.x = topLeft.x;
					destination.y = topLeft.y;
					destination.w *= camera.zoom;
					destination.h *= camera.zoom;
					
					SDL_RenderTexture(renderer, chunk->texture, nullptr, &destination);
					
				}
			}
		}
	
	};
}

#endif