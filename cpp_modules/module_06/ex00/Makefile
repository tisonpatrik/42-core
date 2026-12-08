NAME        := convert
TEST_NAME   := convert_tests
BIN_DIR     := bin

CXX         := c++
CXXFLAGS    := -Wall -Wextra -Werror -std=c++98
DEPFLAGS    := -MMD -MP

RM          := rm -f
RM_RF       := rm -rf
MKDIR_P     := mkdir -p


# Shared by the program and the tests, each adds its own main
SRCS        := ScalarConverter.cpp \
               detect.cpp \
               numeric.cpp \
               print.cpp

OBJS        := $(SRCS:%.cpp=$(BIN_DIR)/%.o)
MAIN_OBJ    := $(BIN_DIR)/main.o
TEST_OBJ    := $(BIN_DIR)/tests.o
DEPS        := $(OBJS:.o=.d) $(MAIN_OBJ:.o=.d) $(TEST_OBJ:.o=.d)


all: $(NAME)

$(NAME): $(MAIN_OBJ) $(OBJS)
	@$(CXX) $(CXXFLAGS) $(LDFLAGS) $^ $(LDLIBS) -o $@
	@echo "Successfully built: $(NAME)"

$(TEST_NAME): $(TEST_OBJ) $(OBJS)
	@$(CXX) $(CXXFLAGS) $(LDFLAGS) $^ $(LDLIBS) -o $@
	@echo "Successfully built: $(TEST_NAME)"

test: $(TEST_NAME)
	@./$(TEST_NAME)


$(BIN_DIR)/%.o: %.cpp Makefile
	@$(MKDIR_P) $(dir $@)
	@$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(DEPFLAGS) -c $< -o $@


clean:
	@$(RM_RF) $(BIN_DIR)

fclean: clean
	@$(RM) $(NAME) $(TEST_NAME)

re: fclean
	@$(MAKE) --no-print-directory all

-include $(DEPS)

.PHONY: all clean fclean re test
