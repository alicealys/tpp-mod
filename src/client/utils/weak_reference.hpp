#pragma once

namespace utils
{
	template <typename T>
	class weak_reference
	{
	public:
		struct block
		{
			T* pointer = nullptr;
			std::atomic_int64_t ref_count = 0;
		};

		weak_reference() = default;

		weak_reference(const weak_reference& other) noexcept
		{
			this->operator=(other);
		}

		weak_reference(weak_reference&& other) noexcept
		{
			this->operator=(other);
		}

		weak_reference& operator=(const weak_reference& other) noexcept
		{
			if (this != &other)
			{
				this->set_block(other.block_);
			}

			return *this;
		}

		weak_reference& operator=(weak_reference&& other) noexcept
		{
			if (this != &other)
			{
				this->set_block(other.block_);
				other.remove_reference();
			}

			return *this;
		}

		~weak_reference()
		{
			this->set_block(nullptr);
		}

		static weak_reference create(T* pointer)
		{
			const auto inst = new block();
			inst->pointer = pointer;
			return std::move(weak_reference(inst));
		}

		void add_reference()
		{
			if (this->block_ != nullptr)
			{
				this->block_->ref_count++;
			}
		}

		void remove_reference()
		{
			if (this->block_ != nullptr && --this->block_->ref_count <= 0)
			{
				delete this->block_;
			}

			this->block_ = nullptr;
		}

		void clear_pointer()
		{
			if (this->block_ != nullptr)
			{
				this->block_->pointer = nullptr;
			}
		}

		void reset()
		{
			this->set_block(nullptr);
		}

		T* get() const
		{
			if (this->block_ == nullptr)
			{
				return nullptr;
			}

			return this->block_->pointer;
		}

		operator T* () const
		{
			return this->get();
		}

	private:
		weak_reference(block* block)
		{
			this->set_block(block);
		}

		void set_block(block* block)
		{
			if (block != nullptr)
			{
				block->ref_count++;
			}

			this->remove_reference();
			this->block_ = block;
		}

		block* block_ = nullptr;

	};
}
