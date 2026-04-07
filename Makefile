all:
	mkdir -p build && cd build && cmake .. && make
	cp build/myteams_server .
	cp build/myteams_cli .

clean:
	rm -rf build

fclean: clean
	rm -f myteams_server myteams_cli

re: fclean all

.PHONY: all clean fclean re