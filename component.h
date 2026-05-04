#pragma once

namespace component
{
	struct Transform
	{
		glm::vec3 translation{ 0.0f };
		glm::vec3 rotation{ 0.0f };
		glm::vec3 scale{ 1.0f };

		glm::mat4 model_matrix{ 1.0f };

		void update_model_matrix()
		{
			model_matrix = glm::translate(glm::mat4(1.0f), translation)
				* glm::eulerAngleZYX(rotation.z, rotation.y, rotation.x)
				* glm::scale(glm::mat4(1.0f), scale);
		}
	};


	struct Mesh
	{
		GLuint vao{ 0 };
		GLuint vbo{ 0 };
		GLuint ebo{ 0 };
		int id{ -1 };
		static int counter;

		Mesh() // constructor with no parameters, e.g. Mesh a; calls this constructor
		{
			Init();
			counter++;
			id = counter;
			printf("New mesh %d\n", id);
		}

		Mesh(const Mesh& mesh) // explicit copy constructor, e.g. Mesh b = a; calls this constructor
		{
			vao = mesh.vao;
			vbo = mesh.vbo;
			ebo = mesh.ebo;
			counter++;
			id = counter;
			printf("New mesh %d\n", id);
		}

		Mesh(Mesh&&) noexcept = default; // forces implicit move constructor (because a copy constructor, a copy assignment operator, a destructor (even if default but user - provided), or a move constructor / assignment operator prevent the implicit move constructor), e.g. Mesh a = make_mesh(); or Mesh b = std::move( a ); calls this constructor

		Mesh& operator=(const Mesh&) = delete; // remove implicit copy assignment operator, e.g. b = a; calls this operator
		/*Mesh & operator=(const Mesh & a) // re-enable implicit copy assignment operator
		{
			printf( "Mesh buffers have been created.\n" );
			return *this;
		}*/

		Mesh& operator=(Mesh&&) = delete;
		/*Mesh & operator=(Mesh && a) // re-enable implicit move assignment operator, i.e. b = std::move( a ) calls this operator
		{
			printf( "Mesh buffers have been created.\n" );
			return *this;
		}*/

		void Init()
		{
			vao = 1;
			vbo = 2;
			ebo = 3;

			printf("Mesh buffers have been created.\n");
		}

		~Mesh()
		{
			vao = 0;
			vbo = 0;
			ebo = 0;

			printf("Mesh buffers have been deallocated.\n");
			printf("Delete mesh %d\n", id);
		}
	};

	inline int Mesh::counter = 0;

	class Complex
	{
	public:
		void Init(const int a)
		{
			a_ = a;
		}

		int a() const
		{
			return a_;
		}

	private:
		int a_{ 0 };
	};
}
