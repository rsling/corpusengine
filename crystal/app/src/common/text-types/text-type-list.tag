<text-type-list>
    <ui-filtering-list ref="list"
            show-all=1
            show-filter-options=1
            query={opts.textType.query}
            mode={opts.textType.mode}
            match-case={opts.textType.matchCase}
            options={optionList}
            name={textTypeName}
            loading={opts.textType.isLoading}
            filter={filterFunction}
            on-change={onListChange}
            on-filter-change={onFilterChange}
            on-input={onInput}
            on-scroll-to-bottom={opts.textType.dynamic ? onScrolledToBottom: null}></ui-filtering-list>
    <div if={optionList.length == (hasRegexOption ? 1 : 0) && query !== "" && !opts.textType.isLoading}
            class="emptyContent white">
        <i class="material-icons notranslate">space_bar</i>
        <div class="title">{_("nothingFound")}</div>
    </div>

    <script>
        this.textTypesTag = this.parent.textTypesTag
        this.textTypeName = this.opts.textType.name
        this.query = this.opts.textType.query || ""
        this.mode = this.opts.textType.mode || "containing"

        textTypeListFilter(option){
            if(this.query === "" || this.opts.textType.dynamic || option.value.startsWith("%RE%")){
                return true
            }
            let query = this.matchCase ? this.query : this.query.toLowerCase()
            // notContaining: show values that DO contain the query so the user can pick which to exclude
            let filterMode = this.mode === "notContaining" ? "containing" : this.mode
            let regex = getFilterRegEx(query, filterMode)
            let label = this.matchCase ? option.label : option.label.toLowerCase()
            return label.match(regex)
        }

        updateAttributes(){
            let modeLabel = {
                'startingWith': 'useAllValuesStartingWith',
                'endingWith': 'useAllValuesEndingWith',
                'containing': 'useAllValuesContaining',
                'matchingRegex': 'useAllMatchingValues',
                'notContaining': 'useAllValuesNotContaining',
            }[this.mode];
            this.isEmpty = !this.textTypesTag.getSelection(this.textTypeName).length
            this.optionList = []
            this.hasRegexOption = false
            if(this.query && this.isEmpty && this.mode != "exactMatch"){
                this.optionList = [{
                    generator: () => {
                        return '<span class="useAsRegEx">'
                            + _(modeLabel, ['<b>' + this.query + '</b>'])
                            + '</span>'
                    },
                    value: "%RE%" + (this.matchCase ? "" : "(?i)") + window.getFilterRegEx(this.query, this.mode, true)
                }]
                this.hasRegexOption = true
            }
            let filteredList = this.textTypesTag.getTextTypeOptionsList(this.textTypeName).filter(this.textTypeListFilter)
            this.optionList = this.optionList.concat(filteredList)
        }
        this.updateAttributes()

        getAllOptions(){
            return this.optionList.map((option) => {
                return option.value
            })
        }

        onListChange(value){
            // notContaining: convert the selected value into a NOT-regex so the search
            // excludes texts where this text type contains the chosen value
            if(this.mode === "notContaining" && !value.startsWith("%RE%")){
                let caseFlag = this.matchCase ? "" : "(?i)"
                value = "%RE%" + caseFlag + "^(?!.*" + window.escapeRE(value) + ").*$"
            }
            this.textTypesTag.addTextType(this.textTypeName, value)
            this.update()
        }

        onScrolledToBottom(textTypeName){
            this.textTypesTag.loadMoreTextType(textTypeName)
        }

        this.debounceHandle = null
        onInputDebounced(){
            clearTimeout(window.debounceHandle)
            window.debounceHandle = setTimeout(this.changeTextType.bind(this), 500)
        }

        changeTextType(){
            let query = this.matchCase ? this.query : this.query.toLowerCase()
            // notContaining: load/display values that DO contain the query so the user
            // can see which values they are about to exclude; the NOT logic is applied
            // in onListChange when the user actually selects a value
            let filterMode = this.mode === "notContaining" ? "containing" : this.mode
            let valueObj = {
                query: this.query,
                mode: this.mode,
                matchCase: this.matchCase,
                filter: getFilterRegEx(query, filterMode, true)
            }
            if(["filter", "mode", "matchCase"].some(key => {
                return valueObj[key] !== this.opts.textType[key]
            })){
                this.textTypesTag.changeTextType(this.textTypeName, valueObj)
                if(this.opts.textType.dynamic){
                    this.textTypesTag.loadTextType(this.textTypeName)
                }
            }
        }

        onInput(query){
            this.query = query
            this.filter()
        }

        onFilterChange(query, mode, matchCase){
            if(this.query != query || this.mode !== mode || this.matchCase != matchCase){
                this.query = query
                this.mode = mode
                this.matchCase = matchCase
                this.filter()
            }
        }

        filter(){
            if(this.opts.textType.dynamic) {
                this.onInputDebounced()
            } else {
                // Persist mode/query/filter to the model so the filter-input dropdown
                // does not visually revert on the next render (dynamic types do this
                // via the debounced changeTextType path)
                this.changeTextType()
                this.update()
            }
        }

        filterFunction(){
            // disable default filtering
            return true
        }

        this.on("update", this.updateAttributes)
    </script>
</text-type-list>
