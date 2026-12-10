#ifndef IMPERAENGINE_IMPERAENGINE_HPP
#define IMPERAENGINE_IMPERAENGINE_HPP

#include "JSONFile.hpp"
#include "Map/Camera.hpp"
#include "Map/MapChunkManager.hpp"
#include "Map/MapCompiler.hpp"
#include "Map/MapRenderer.hpp"
#include "Map/Map.hpp"

#include <spdlog/spdlog.h>
#include <spdlog/sinks/basic_file_sink.h>

#include <memory>
#include <typeindex>

namespace impera {

		
	class GameState {
	
		protected:
		
		
		template<class GameStateType>
		void changeGameState() {
		
		}
		
		public:
		
		virtual bool onInit() = 0;
		virtual void onEvent(const SDL_Event& event) = 0;
		virtual void onUpdate() = 0;
		virtual void onDraw(SDL_Renderer* renderer) = 0;

	};
	
	class DataContainer {
		
		public:
		virtual ~DataContainer() = default;
	
	};
	
	class ImperaEngine {
	
		SDL_Window* m_Window = nullptr;
		SDL_Renderer* m_Renderer = nullptr;
		
		std::string m_Title = "ImperaEngine";
		
		std::shared_ptr<GameState> m_ActiveGameState = nullptr;
		
		std::unordered_map<std::type_index, std::unique_ptr<DataContainer>> m_DataContainers;
	
		public:
		~ImperaEngine() {
			SDL_DestroyRenderer(m_Renderer);
			SDL_DestroyWindow(m_Window);
			SDL_Quit();
		}
		
		template<class T>
		void registerDataContainer() {
			auto id = std::type_index(typeid(T));
			m_DataContainers[id] = std::make_unique<T>();
		}
		
		template<class T>
		T* getDataContainer() {
			auto id = std::type_index(typeid(T));
			auto it = m_DataContainers.find(id);
			if(it == m_DataContainers.end()) {
				return nullptr;
			}
			return static_cast<T*>(it->second.get());
		}
		
		template<class GameStateType>
		void setActiveGameState() {
			m_ActiveGameState = std::make_unique<GameStateType>();
		}
		
		void setTitle(const std::string& title) {
			m_Title = title;
		}
		
		int run(int argc, char** argv) {

			auto logger = spdlog::basic_logger_mt("ImperaEngine", "ImperaEngine.log.txt", true);
			spdlog::set_default_logger(logger);

			spdlog::info("Starting Impera Engine v0.1.0");
		
			spdlog::info("Init SDL");
			if(!SDL_Init(SDL_INIT_VIDEO)) {
				spdlog::error("Failed to initialise SDL: {}", SDL_GetError());
				return -1;
			}
			
			spdlog::info("Create SDL_Window");
			m_Window = SDL_CreateWindow(m_Title.c_str(), 1280, 720, 0);
			if(!m_Window) {
				spdlog::error("Failed to create SDL_Window: {}", SDL_GetError());
				return -2;
			}
			
			spdlog::info("Create SDL_Renderer");
			m_Renderer = SDL_CreateRenderer(m_Window, nullptr);
			if(!m_Renderer) {
				spdlog::error("Failed to create SDL_Renderer: {}", SDL_GetError());
				return -3;
			}
			
			if(m_ActiveGameState) {
				m_ActiveGameState->onInit();
			}
								
			bool isOpen = true;
			SDL_Event event;
			while(isOpen && m_ActiveGameState) {
				auto gameState = m_ActiveGameState;
				while(SDL_PollEvent(&event)) {
					switch(event.type) {
						case SDL_EVENT_QUIT:
							isOpen = false;
						break;
					}
					m_ActiveGameState->onEvent(event);
				}
				m_ActiveGameState->onUpdate();
				m_ActiveGameState->onDraw(m_Renderer);
				SDL_RenderPresent(m_Renderer);
				SDL_RenderClear(m_Renderer);
			}
			spdlog::info("Finished");
			return 0;
		}
	
	
	};


}

#endif